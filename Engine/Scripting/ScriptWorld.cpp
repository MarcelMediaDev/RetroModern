// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptWorld.cpp
//  Description: Implementation of the script world: the instances of a scene's scripts and their callbacks.
// =====================================================================================================================

#include "Engine/Scripting/ScriptWorld.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/Guid.h"
#include "Engine/Core/Log.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Renderer/RenderTypes.h"
#include "Engine/Renderer/UpscaleLayout.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/ScriptComponents.h"
#include "Engine/Scripting/ScriptApi.h"
#include "Engine/Scripting/ScriptEvents.h"
#include "Engine/Scripting/ScriptSandbox.h"

#include <algorithm>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace rm
{

namespace
{

// An object with a script, as the hierarchy lists it.
struct ScriptedObject
{
    Guid id;
    bool active = true; // the object and everything above it is active
    bool hasPath = false;
};

} // namespace

struct ScriptWorld::State
{
    struct Instance
    {
        sol::table self;
        sol::table module;
        std::string script;
        bool started = false;
        bool disabled = false; // failed to load or raised an error: no more callbacks
    };

    Scene& scene;
    ScriptSandbox sandbox;
    ScriptApiContext api;
    ScriptEvents events;
    // What each script file returned, or nothing for a file that failed (reported once).
    std::unordered_map<std::string, std::optional<sol::table>> modules;
    std::unordered_map<Guid, Instance> instances;

    // Reuse the hierarchy snapshot storage across frame and fixed updates.
    std::vector<ScriptedObject> snapshot;
    std::vector<std::pair<Guid, bool>> pending;

    State(Scene& world, const ComponentRegistry& registry, std::filesystem::path projectRoot, ScriptServices services)
        : scene(world)
        , sandbox(projectRoot)
        , events(
              sandbox, [this](const Guid& owner) { return receives(owner); },
              [this](const Guid& owner, const std::string& event, const std::string& message)
              {
                  RM_LOG_ERROR("Script",
                               "A listener of the event '{}' on '{}' failed, so it gets no more callbacks:\n{}", event,
                               nameOf(owner), message);
                  disable(owner);
              })
    {
        api.scene = &world;
        api.registry = &registry;
        api.arrival = services.arrival;
        api.physics = services.physics;
        api.audio = services.audio;
        api.saveDirectory = std::move(services.saveDirectory);
        if (services.allowSceneRequests)
        {
            api.projectRoot = std::move(projectRoot);
        }
        bindScriptApi(sandbox.lua(), api);
        bindGameplayApi(sandbox.lua(), api);
        events.bind(sandbox.lua());
    }

    // Whether the instance may be called: it exists, works and its object is active.
    [[nodiscard]] bool receives(const Guid& id) const
    {
        const auto found = instances.find(id);
        if (found == instances.end() || found->second.disabled)
        {
            return false;
        }
        const GameObject object = scene.findByGuid(id);
        return object.isValid() && object.isActiveInHierarchy();
    }

    // Stops the instance's callbacks and takes its listeners away.
    void disable(const Guid& id)
    {
        if (const auto found = instances.find(id); found != instances.end())
        {
            found->second.disabled = true;
        }
        events.removeOwner(id);
    }

    // Depth-first in hierarchy order, including inactive objects (flagged), which keep their instances.
    [[nodiscard]] const std::vector<ScriptedObject>& scripted()
    {
        snapshot.clear();
        pending.clear();
        for (auto root = scene.rootObjects().rbegin(); root != scene.rootObjects().rend(); ++root)
        {
            pending.emplace_back(*root, true);
        }
        while (!pending.empty())
        {
            const auto [id, parentActive] = pending.back();
            pending.pop_back();
            const GameObject object = scene.findByGuid(id);
            const bool active = parentActive && object.isActive();
            if (const auto* component = object.tryGetComponent<ScriptComponent>())
            {
                snapshot.push_back({id, active, !component->script.empty()});
            }
            const auto& children = object.getComponent<HierarchyComponent>().children;
            for (auto child = children.rbegin(); child != children.rend(); ++child)
            {
                pending.emplace_back(*child, active);
            }
        }
        return snapshot;
    }

    [[nodiscard]] std::string nameOf(const Guid& id)
    {
        const GameObject object = scene.findByGuid(id);
        return object.isValid() ? object.name() : std::string("(destroyed object)");
    }

    // Calls the callback if the script has it. An error is reported and disables the instance.
    template <typename... Arguments>
    void call(const Guid& id, Instance& instance, const char* callback, const Arguments&... arguments)
    {
        if (instance.disabled)
        {
            return;
        }
        const sol::object found = instance.self[callback];
        if (found.get_type() != sol::type::function)
        {
            return;
        }
        sol::protected_function function = found.as<sol::protected_function>();
        function.set_error_handler(sandbox.traceback());
        sandbox.startBudget();
        const ScriptEvents::Scope scope(events, id);
        const sol::protected_function_result result = function(instance.self, arguments...);
        if (!result.valid())
        {
            const sol::error error = result;
            RM_LOG_ERROR("Script", "{} of '{}' failed, so it gets no more callbacks:\n{}", callback, nameOf(id),
                         error.what());
            disable(id);
        }
    }

    [[nodiscard]] const std::optional<sol::table>& moduleOf(const std::string& script)
    {
        auto found = modules.find(script);
        if (found == modules.end())
        {
            Result<sol::table> module = sandbox.loadModule(script);
            if (!module)
            {
                RM_LOG_ERROR("Script", "The script could not be used: {}", module.error().message);
            }
            found = modules.emplace(script, module ? std::optional<sol::table>(*module) : std::nullopt).first;
        }
        return found->second;
    }

    // Makes the instance of an object's script and calls onCreate. A script that cannot be used leaves a disabled
    // instance, so it is not tried every frame.
    void create(const Guid& id, const ScriptComponent& component)
    {
        Instance& instance = instances[id];
        instance.script = component.script;
        const std::optional<sol::table>& module = moduleOf(component.script);
        if (!module)
        {
            instance.disabled = true;
            return;
        }
        sol::state& lua = sandbox.lua();
        sol::table properties = lua.create_table();
        for (const ScriptProperty& declared : ScriptSandbox::declaredProperties(*module))
        {
            TableValue value = declared.defaultValue;
            if (const auto given = component.values.find(declared.name);
                given != component.values.end() && given->second.index() == value.index())
            {
                value = given->second;
            }
            std::visit([&](const auto& item) { properties[declared.name] = item; }, value);
        }
        sol::table lookup = lua.create_table();
        lookup[sol::meta_function::index] = *module;
        instance.module = *module;
        instance.self = lua.create_table();
        instance.self[sol::metatable_key] = lookup;
        instance.self["gameObject"] = makeScriptObject(api, id);
        instance.self["properties"] = properties;
        call(id, instance, "onCreate");
    }

    void end(const Guid& id)
    {
        const auto found = instances.find(id);
        if (found != instances.end())
        {
            call(id, found->second, "onDestroy");
            events.removeOwner(id);
            instances.erase(found);
        }
    }

    [[nodiscard]] bool alive(const Guid& id) { return scene.findByGuid(id).isValid(); }

    // Calls the object's callback with `arguments`, if its script can be told: it has started and receives callbacks.
    template <typename... Arguments>
    void tell(const Guid& id, const char* callback, const Arguments&... arguments)
    {
        const auto found = instances.find(id);
        if (found != instances.end() && found->second.started && receives(id))
        {
            call(id, found->second, callback, arguments...);
        }
    }

    // Tells the object's script it met `other`, if it can be told.
    void meet(const Guid& id, const char* callback, const Guid& other)
    {
        if (alive(other))
        {
            tell(id, callback, makeScriptObject(api, other));
        }
    }
};

ScriptWorld::ScriptWorld(Scene& scene, const ComponentRegistry& registry, std::filesystem::path projectRoot,
                         ScriptServices services)
    : m_state(std::make_unique<State>(scene, registry, std::move(projectRoot), services))
{
}

ScriptWorld::~ScriptWorld()
{
    State& state = *m_state;
    std::vector<Guid> remaining;
    for (const auto& [id, instance] : state.instances)
    {
        remaining.push_back(id);
    }
    for (const Guid& id : remaining)
    {
        state.end(id);
    }
}

std::optional<ScriptPointer> scriptPointerAt(const RenderSettings& settings, uint32_t width, uint32_t height,
                                              glm::vec2 position, bool down)
{
    if (width == 0 || height == 0)
    {
        return std::nullopt;
    }
    const UpscaleLayout layout = computeUpscaleLayout(settings, width, height);
    const PixelRect& image = layout.output;
    if (image.width == 0 || image.height == 0)
    {
        return std::nullopt;
    }
    const glm::vec2 bottomLeft{image.x, image.y};
    const glm::vec2 fromBottom{position.x, static_cast<float>(height) - position.y};
    const glm::vec2 uv = (fromBottom - bottomLeft) / glm::vec2(image.width, image.height);
    if (uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f)
    {
        return std::nullopt;
    }
    return ScriptPointer{uv * 2.0f - glm::vec2(1.0f),
                         static_cast<float>(layout.internalWidth) / static_cast<float>(layout.internalHeight), down};
}

void ScriptWorld::update(float seconds, const InputState* input, std::optional<ScriptPointer> pointer)
{
    State& state = *m_state;
    state.api.delta = seconds;
    state.api.input = input;
    state.api.pointer = pointer;
    state.api.spawned = 0;
    state.api.elapsed += seconds;
    const auto& objects = state.scripted();

    // Instances whose object is gone or whose script changed end first.
    std::vector<Guid> ending;
    for (const auto& [id, instance] : state.instances)
    {
        const GameObject object = state.scene.findByGuid(id);
        const auto* component = object.isValid() ? object.tryGetComponent<ScriptComponent>() : nullptr;
        if (!component || component->script != instance.script)
        {
            ending.push_back(id);
        }
    }
    for (const Guid& id : ending)
    {
        state.end(id);
    }

    std::vector<Guid> created;
    for (const ScriptedObject& object : objects)
    {
        if (object.active && object.hasPath && !state.instances.contains(object.id))
        {
            state.create(object.id, state.scene.findByGuid(object.id).getComponent<ScriptComponent>());
            created.push_back(object.id);
        }
    }
    for (const Guid& id : created)
    {
        if (const auto found = state.instances.find(id); found != state.instances.end() && state.alive(id))
        {
            found->second.started = true;
            state.call(id, found->second, "onStart");
        }
    }
    for (const ScriptedObject& object : objects)
    {
        const auto found = state.instances.find(object.id);
        if (object.active && found != state.instances.end() && found->second.started && state.alive(object.id))
        {
            state.call(object.id, found->second, "onUpdate", seconds);
        }
    }
}

void ScriptWorld::fixedUpdate(float seconds)
{
    State& state = *m_state;
    state.api.fixedDelta = seconds;
    state.api.spawned = 0;
    for (const ScriptedObject& object : state.scripted())
    {
        const auto found = state.instances.find(object.id);
        if (object.active && found != state.instances.end() && found->second.started && state.alive(object.id))
        {
            state.call(object.id, found->second, "onFixedUpdate", seconds);
        }
    }
}

void ScriptWorld::setFocus(const Guid& target)
{
    State& state = *m_state;
    if (target == state.api.focus)
    {
        return;
    }
    const Guid previous = state.api.focus;
    state.api.focus = target;
    if (previous.isValid())
    {
        state.tell(previous, "onUnfocus");
    }
    if (target.isValid())
    {
        state.tell(target, "onFocus");
    }
}

void ScriptWorld::interact(const Guid& target, const Guid& interactor)
{
    State& state = *m_state;
    state.meet(target, "onInteract", interactor);
}

void ScriptWorld::click(const Guid& button)
{
    m_state->tell(button, "onClick");
}

void ScriptWorld::physicsStepped()
{
    State& state = *m_state;
    if (state.api.physics == nullptr)
    {
        return;
    }
    for (const PhysicsEvent& event : state.api.physics->events())
    {
        const char* callback = nullptr;
        switch (event.type)
        {
        case PhysicsEventType::TriggerEnter:
            callback = "onTriggerEnter";
            break;
        case PhysicsEventType::TriggerExit:
            callback = "onTriggerExit";
            break;
        case PhysicsEventType::CollisionEnter:
            callback = "onCollisionEnter";
            break;
        case PhysicsEventType::CollisionExit:
            callback = "onCollisionExit";
            break;
        }
        RM_ASSERT(callback != nullptr, "A physics event has a type");
        state.meet(event.first, callback, event.second);
        state.meet(event.second, callback, event.first);
    }
}

void ScriptWorld::applyPresentation(RenderSettings& settings) const
{
    settings.elapsedSeconds = static_cast<float>(m_state->api.elapsed);
    if (m_state->api.renderBudget)
    {
        settings.maximumHeight = m_state->api.renderBudget;
        settings.shadows.reset();
    }
    if (m_state->api.smoothRendering)
    {
        settings.internalHeight = 0;
        settings.textureFilter = TextureFilter::Trilinear;
        settings.affineTextureMapping = 0.0f;
        settings.vertexSnapPixels = 0.0f;
        settings.vertexPrecision = 0.0f;
        settings.depthPrecision = 0.0f;
        settings.colorBitsPerChannel = 0;
        settings.dithering = false;
    }
}

int ScriptWorld::destination() const
{
    return m_state->api.destination;
}

bool ScriptWorld::wantsRelativeMouse() const
{
    return m_state->api.captureMouse;
}

std::filesystem::path ScriptWorld::takeSceneRequest()
{
    return std::exchange(m_state->api.sceneRequest, {});
}

} // namespace rm

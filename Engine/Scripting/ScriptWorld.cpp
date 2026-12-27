// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptWorld.cpp
//  Description: Implementation of the script world: the instances of a scene's scripts and their callbacks.
// =====================================================================================================================

#include "Engine/Scripting/ScriptWorld.h"
#include "Engine/UI/WorldScreens.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/Guid.h"
#include "Engine/Core/Log.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Renderer/RenderPresets.h"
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
    WorldScreens screens;
    ScriptSandbox sandbox;
    ScriptApiContext api;
    ScriptEvents events;
#if defined(RM_ENABLE_ASSERTS)
    sol::protected_function prepareReload;
#endif
    // What each script file returned, or nothing for a file that failed (reported once).
    std::unordered_map<std::string, std::optional<sol::table>> modules;
    std::unordered_map<Guid, Instance> instances;

    // Reuse the hierarchy snapshot storage across frame and fixed updates.
    std::vector<ScriptedObject> snapshot;
    std::vector<std::pair<Guid, bool>> pending;

    State(Scene& world, const ComponentRegistry& registry, std::filesystem::path projectRoot, ScriptServices services)
        : scene(world)
        , screens(services.documents ? projectRoot : std::filesystem::path{})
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
        api.screens = &screens;
        api.scene = &world;
        api.registry = &registry;
        api.arrival = services.arrival;
        api.physics = services.physics;
        api.audio = services.audio;
        api.saveDirectory = std::move(services.saveDirectory);
        if (services.allowGuests && !projectRoot.empty())
        {
            api.guestRoot = projectRoot / "Games";
        }
        api.hosted = services.hosted;
        if (services.allowSceneRequests)
        {
            api.projectRoot = std::move(projectRoot);
        }
        bindScriptApi(sandbox.lua(), api);
        bindGameplayApi(sandbox.lua(), api);
        events.bind(sandbox.lua());
#if defined(RM_ENABLE_ASSERTS)
        // Capture trusted primitives before any project code can replace globals.
        prepareReload = sandbox.lua().script(R"lua(
            local kind, raw, put, nextKey, meta, fail = type, rawget, rawset, next, getmetatable, error
            return function(instance, replacement, firstId, hasListeners)
                local data, skip, deferred, listeners = {}, {}, {}, {}
                local seen = {[instance]=data}
                local transient = raw(replacement,"reloadTransient")
                if transient ~= nil then
                    if kind(transient) ~= "table" then fail("reloadTransient must be a list of fields") end
                    for i,key in nextKey,transient do
                        if kind(i) ~= "number" or kind(key) ~= "string" or key == "properties" or key == "gameObject" then
                            fail("invalid reloadTransient field")
                        end
                        skip[key] = true
                    end
                end
                local function copy(v, depth)
                    if depth > 64 then fail("reload state too deep") end
                    local t = kind(v)
                    if t == "number" or t == "boolean" or t == "string" or t == "nil" then return v end
                    if seen[v] then return seen[v] end
                    if t ~= "table" or meta(v) ~= nil then fail("unsupported reload state: "..t) end
                    local out = {}
                    seen[v] = out
                    for k,x in nextKey,v do
                        local key = copy(k,depth+1)
                        if kind(x) == "userdata" then
                            deferred[#deferred+1] = {out,key,x}
                        else
                            out[key] = copy(x,depth+1)
                        end
                    end
                    return out
                end
                for k,v in nextKey,instance do
                    if not skip[k] then
                        local key = copy(k,0)
                        if k == "gameObject" or kind(v) == "userdata" then
                            deferred[#deferred+1] = {data,key,v}
                        else
                            data[key] = copy(v,0)
                        end
                    end
                end
                local open = true
                local function subscribe(name, callback)
                    if not open then fail("subscribe is only available during onAfterReload") end
                    if kind(name) ~= "string" or name == "" or kind(callback) ~= "function" then
                        fail("subscribe expects an event name and callback")
                    end
                    local id = firstId + #listeners
                    if id >= 4294967295 then fail("listener IDs exhausted") end
                    listeners[#listeners+1] = {name,callback}
                    return id
                end
                local before, after = raw(replacement,"onBeforeReload"), raw(replacement,"onAfterReload")
                local previous
                if before then previous = before(data) end
                if after then after(data,previous,subscribe) end
                open = false
                if hasListeners and #listeners == 0 and raw(replacement,"dropListeners") ~= true then
                    fail("replace subscriptions with subscribe or explicitly set dropListeners=true")
                end
                local function restore()
                    for i=1,#deferred do
                        local field=deferred[i]
                        if raw(field[1],field[2]) ~= nil then fail("migration overwrote a retained engine reference") end
                        put(field[1],field[2],field[3])
                    end
                end
                return data,listeners,restore
            end
        )lua");
        prepareReload.set_error_handler(sandbox.traceback());
#endif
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

#if defined(RM_ENABLE_ASSERTS)
uint32_t ScriptWorld::reloadChanged(uint32_t& failed)
{
    State& state = *m_state;
    auto& sandbox = state.sandbox;
    auto changed = sandbox.changes();
    if (changed.empty())
    {
        return 0;
    }

    if (std::ranges::all_of(changed, [](const std::string& path)
                            { return path.starts_with("Scripts/Lua/Definitions/") && path.ends_with(".lua"); }))
    {
        if (auto updated = sandbox.reloadDefinitions(changed); !updated)
        {
            ++failed;
            RM_LOG_ERROR("Live", "Definition batch rejected: {}", updated.error().message);
            return 0;
        }
        RM_LOG_INFO("Live", "Updated {} definition tables", changed.size());
        return static_cast<uint32_t>(changed.size());
    }

    // A require can be shared or captured by any script. Rebuild the connected world as one unit.
    const bool shared = sandbox.usesModules();
    const auto affected = [&](const std::string& path) { return shared || std::ranges::binary_search(changed, path); };
    sandbox.beginReload();
    const auto reject = [&](const std::string& reason)
    {
        sandbox.finishReload(false);
        ++failed;
        RM_LOG_ERROR("Live", "Lua reload rejected for {}. Previous callbacks retained. {}", changed.front(), reason);
        return 0u;
    };
    decltype(state.modules) replacements;
    for (const auto& [path, previous] : state.modules)
    {
        if (!affected(path))
        {
            continue;
        }
        auto staged = sandbox.loadModule(path);
        if (!staged)
        {
            return reject(staged.error().message);
        }
        for (const auto& [key, value] : *staged)
        {
            if (key.get_type() == sol::type::string && key.as<std::string>().starts_with("on") &&
                value.get_type() != sol::type::function)
            {
                return reject(path + " has a non-function callback " + key.as<std::string>());
            }
        }
        replacements.emplace(path, *staged);
    }

    auto& lua = sandbox.lua();
    // Existing callbacks retain their owners and order on rejection. Only the copy is edited.
    ScriptEvents stagedEvents = state.events;
    std::vector<sol::protected_function> restore;
    std::unordered_map<Guid, sol::table> candidates;
    for (const auto& [id, instance] : state.instances)
    {
        if (!affected(instance.script))
        {
            continue;
        }
        if (instance.disabled)
        {
            return reject(instance.script + " requires a clean restart for disabled instances");
        }
        const auto& module = *replacements.at(instance.script);
        sandbox.startBudget();
        auto result =
            state.prepareReload(instance.self, module, stagedEvents.nextListenerId(), state.events.hasListeners(id));
        if (!result.valid())
        {
            const sol::error error = result;
            return reject(error.what());
        }
        sol::table candidate = result.get<sol::table>(0);
        const auto listeners = result.get<sol::table>(1);
        restore.push_back(result.get<sol::protected_function>(2));
        stagedEvents.removeOwner(id);
        const ScriptEvents::Scope scope(stagedEvents, id);
        for (size_t i = 1; i <= listeners.size(); ++i)
        {
            const auto pair = listeners.get<sol::table>(i);
            stagedEvents.on(pair.get<std::string>(1), pair.get<sol::protected_function>(2));
        }
        auto lookup = lua.create_table();
        lookup[sol::meta_function::index] = module;
        candidate[sol::metatable_key] = lookup;
        candidates.emplace(id, std::move(candidate));
    }
    // No user callback runs once engine objects are reattached, even across shared module closures.
    for (auto& attach : restore)
    {
        sandbox.startBudget();
        auto result = attach();
        if (!result.valid())
        {
            const sol::error error = result;
            return reject(error.what());
        }
    }
    sandbox.finishReload(true);
    state.events.commitListeners(stagedEvents);
    for (auto& [path, module] : replacements)
    {
        state.modules.at(path) = std::move(module);
    }
    for (auto& [id, candidate] : candidates)
    {
        auto& instance = state.instances.at(id);
        instance.self = std::move(candidate);
        instance.module = *state.modules.at(instance.script);
    }
    RM_LOG_INFO("Live", "Reloaded {} Lua instances after {} changed", candidates.size(), changed.front());
    return static_cast<uint32_t>(candidates.size());
}
#endif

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
    state.screens.pointer(pointer ? std::optional{pointer->ndc} : std::nullopt, pointer ? pointer->aspectRatio : 1.f,
                          pointer && pointer->down);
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

void ScriptWorld::applyPresentation(RenderSettings& settings, bool previewPreset) const
{
    const auto* preset = findRenderPreset(m_state->scene.environment().renderPreset);
    if (preset)
    {
        const auto debug = settings.debugView;
        const auto fog = settings.fog;
        settings = preset->settings();
        settings.debugView = debug;
        settings.fog = fog;
    }
    const bool explicitLook = preset || previewPreset;
    settings.elapsedSeconds = static_cast<float>(m_state->api.elapsed);
    settings.groundMask = m_state->api.groundMask;
    settings.cinematicStrength = m_state->api.cinematicStrength;
    settings.lensDefocus = m_state->api.lensDefocus;
    settings.desaturation = m_state->api.desaturation;
    if (m_state->api.renderBudget)
    {
        settings.maximumHeight = m_state->api.renderBudget;
        if (!m_state->api.shadowResolution)
        {
            settings.shadows.reset();
        }
    }
    if (m_state->api.shadowResolution && !explicitLook)
    {
        settings.shadows = ShadowSettings{.resolution = m_state->api.shadowResolution, .soft = true};
    }
    if (m_state->api.smoothRendering && !explicitLook)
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

WorldScreens& ScriptWorld::screens()
{
    return m_state->screens;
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

std::optional<std::filesystem::path> ScriptWorld::takeGuestRequest()
{
    return std::exchange(m_state->api.guestRequest, std::nullopt);
}

void ScriptWorld::setGuestRunning(bool running)
{
    m_state->api.guestRunning = running;
}

bool ScriptWorld::guestFocused() const
{
    return m_state->api.guestFocused;
}

std::vector<ScriptMessage> ScriptWorld::takeMessages()
{
    return std::exchange(m_state->api.outbox, {});
}

void ScriptWorld::deliver(std::vector<ScriptMessage> messages)
{
    auto& inbox = m_state->api.inbox;
    for (auto& message : messages)
        inbox.push_back(std::move(message));
    if (inbox.size() > kMaxQueuedMessages)
    {
        if (!std::exchange(m_state->api.droppingMessages, true))
            RM_LOG_WARN("Script", "Unread messages beyond {} are dropped, oldest first", kMaxQueuedMessages);
        inbox.erase(inbox.begin(), inbox.begin() + static_cast<std::ptrdiff_t>(inbox.size() - kMaxQueuedMessages));
    }
}

} // namespace rm

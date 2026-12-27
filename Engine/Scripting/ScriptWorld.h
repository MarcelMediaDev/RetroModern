// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptWorld.h
//  Description: Runs the Lua scripts of one scene: makes an instance of each ScriptComponent's script and calls its
//               callbacks while the game runs. The header has no Lua types.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <glm/vec2.hpp>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace rm
{

class AudioWorld;
class ComponentRegistry;
class InputState;
class PhysicsWorld;
class Scene;
class WorldScreens;
struct RenderSettings;

struct ScriptPointer
{
    glm::vec2 ndc; // within the rendered scene, +Y up
    float aspectRatio = 1.0f;
    bool down = false;
};

// A message between a host world and its guest: rm.guest.send in one, rm.host.receive in the other, and back.
using ScriptValue = std::variant<std::monostate, bool, int64_t, double, std::string>;
struct ScriptMessage
{
    std::string name;
    std::vector<ScriptValue> values;
};
inline constexpr size_t kMaxQueuedMessages = 256; // per direction; send fails beyond it, delivery drops the oldest

[[nodiscard]] std::optional<ScriptPointer> scriptPointerAt(const RenderSettings& settings, uint32_t width,
                                                            uint32_t height, glm::vec2 position, bool down);

// The parts of the game scripts can reach besides the scene. A part that is null makes its rm.* functions raise an
// error that says so. They must outlive the world.
struct ScriptServices
{
    PhysicsWorld* physics = nullptr; // rm.physics, and the trigger and collision callbacks
    AudioWorld* audio = nullptr;     // rm.audio
    bool allowSceneRequests = false; // the host consumes requests between frames
    int arrival = 0;
    std::filesystem::path saveDirectory{}; // host override for isolated sessions, never supplied by Lua
    bool documents = true;    // rm.screen availability in this script world
    bool allowGuests = false; // rm.guest can ask the host to run a project from the project's Games folder
    bool hosted = false;      // rm.host reaches the project that runs this one as its guest
};

// A script is a Lua file in the project's Scripts/Lua folder that returns a table (the module). For every active
// object with a ScriptComponent there is one instance of it, a table that looks things up in the module. Its callbacks
// are the module's functions, called with the instance as `self`, in this order:
//   onCreate(self)          when the instance is made
//   onStart(self)           once, before its first update
//   onUpdate(self, dt)      every frame; dt in seconds
//   onFixedUpdate(self, dt) every fixed step, before the physics step
//   onTriggerEnter(self, other), onTriggerExit(self, other), onCollisionEnter(self, other), onCollisionExit(self,
//   other)
//                           after a physics step, for what happened in it (see physicsStepped())
//   onFocus(self), onUnfocus(self), onInteract(self, interactor)
//                           when the player starts or stops looking at the object, or uses it (see setFocus())
//   onClick(self)           when the player clicks the object's interface button (see click())
//   onDestroy(self)         when the object is destroyed, its script is changed or removed, or the world ends
// `self.gameObject` is the object and `self.properties` the module's `properties` with the values of the component
// where it overrides them. A callback that raises an error is reported with the file and line, and its instance gets
// no more callbacks; everything else goes on. A callback that runs longer than a quarter of a second is stopped with
// an error. Inactive objects get no callbacks and keep their instance.
//
// All scripts of a world share one Lua state in a sandbox (see ScriptSandbox): no os or io library, `require` only
// reads the project's script folder, and `print` writes to the log. Scripts are read once per world, so editing a
// file takes effect in the next world.
class ScriptWorld
{
public:
    // Runs the scripts of `scene` (which must outlive the world) from the project in `projectRoot`; scripts cannot be
    // found when it is empty. Component and property names in scripts are those of `registry`.
    ScriptWorld(Scene& scene, const ComponentRegistry& registry, std::filesystem::path projectRoot,
                ScriptServices services = {});
    // Calls onDestroy for the instances that are left.
    ~ScriptWorld();
#if defined(RM_ENABLE_ASSERTS)
    uint32_t reloadChanged(uint32_t& failed);
#endif
    [[nodiscard]] WorldScreens& screens();
    ScriptWorld(const ScriptWorld&) = delete;
    ScriptWorld& operator=(const ScriptWorld&) = delete;
    ScriptWorld(ScriptWorld&&) = delete;
    ScriptWorld& operator=(ScriptWorld&&) = delete;

    // Makes and starts the instances that are new, calls onUpdate and ends the ones whose object or script is gone.
    // `input` is what rm.input reads during this frame (and the fixed steps after it); null means nothing is pressed.
    void update(float seconds, const InputState* input = nullptr, std::optional<ScriptPointer> pointer = {});
    // Calls onFixedUpdate.
    void fixedUpdate(float seconds);
    // After each physics step: calls the callbacks for the step's events (PhysicsWorld::events()). The two objects of
    // an event each get `other`, the object they met: onTriggerEnter / onTriggerExit when a moving body comes into or
    // leaves a trigger (the trigger's script is told about the body, and the body's script about the trigger), and
    // onCollisionEnter / onCollisionExit when two bodies that are not triggers start or stop touching.
    void physicsStepped();

    // Tells the scripts what the player can use (see findInteractionTarget). When it differs from the last call, the
    // previous object's script gets onUnfocus(self) and the new one onFocus(self); rm.interaction.target() returns the
    // new one. A nil `target` means nothing.
    void setFocus(const Guid& target);
    // The player pressed the use key on `target`: its script gets onInteract(self, interactor), `interactor` being the
    // player's object.
    void interact(const Guid& target, const Guid& interactor);
    // The player clicked the interface button utton (see UiBuilder): its script gets onClick(self).
    void click(const Guid& button);

    // Takes the validated destination queued by rm.scene.requestLoad, or an empty path.
    [[nodiscard]] std::filesystem::path takeSceneRequest();
    [[nodiscard]] int destination() const;
    // Takes what rm.guest asked for since the last call: a validated project descriptor to run, an empty path to stop
    // the guest, or nothing.
    [[nodiscard]] std::optional<std::filesystem::path> takeGuestRequest();
    // What rm.guest.running() reports; the host sets it after acting on a request.
    void setGuestRunning(bool running);
    // Whether the host's scripts route input to the guest (rm.guest.focus).
    [[nodiscard]] bool guestFocused() const;
    // Takes what rm.guest.send or rm.host.send queued since the last call.
    [[nodiscard]] std::vector<ScriptMessage> takeMessages();
    // Queues messages for rm.guest.receive or rm.host.receive, dropping the oldest beyond kMaxQueuedMessages.
    void deliver(std::vector<ScriptMessage> messages);
    [[nodiscard]] bool wantsRelativeMouse() const;
    // A saved scene preset takes priority. The editor can also preview its selected preset over smooth rendering.
    void applyPresentation(RenderSettings& settings, bool previewPreset = false) const;

private:
    struct State;
    std::unique_ptr<State> m_state;
};

} // namespace rm

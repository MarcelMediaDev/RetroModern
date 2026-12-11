// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Scripting/ScriptGameplayTests.cpp
//  Description: Unit tests for the gameplay API of scripts: rm.input, rm.physics, rm.audio, rm.events and the physics
//               callbacks. Everything runs headless: physics steps by hand and audio mixes without a sound device.
// =====================================================================================================================

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Audio/AudioWorld.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Input/InputState.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/AudioComponents.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"
#include "Tests/TestSounds.h"
#include "Tests/Unit/Scripting/ScriptStage.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using Catch::Matchers::ContainsSubstring;

namespace
{

constexpr float kStep = 1.0f / 60.0f;

// A script stage with physics: a frame is what the editor does in one, with one fixed step.
struct PhysicsStage : rm::test::ScriptStage
{
    rm::GeometrySystem geometry;
    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
    rm::ResourceRegistry resources;
    rm::PhysicsWorld physics;

    // Starts the scripts after a first step, which makes the bodies, so casts in the first update find something.
    void startWithPhysics()
    {
        physics.step(scene, geometry, library, terrains, resources, kStep);
        start({.physics = &physics});
    }

    void run(float seconds)
    {
        for (int frame = 0; frame < static_cast<int>(seconds * 60.0f); ++frame)
        {
            world->update(kStep);
            world->fixedUpdate(kStep);
            physics.step(scene, geometry, library, terrains, resources, kStep);
            world->physicsStepped();
        }
    }

    rm::GameObject ground()
    {
        rm::GameObject object = scene.createGameObject("Ground");
        object.addComponent<rm::ShapeComponent>(
            rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {8.0f, 0.5f, 8.0f}});
        return object;
    }
};

bool contains(const std::vector<std::string>& lines, const std::string& line)
{
    return std::ranges::find(lines, line) != lines.end();
}

} // namespace

TEST_CASE("rm.input reads the keys and mouse of the frame it is given", "[scripting][input]")
{
    rm::test::ScriptStage stage;
    stage.write("input.lua", R"(
local S = {}
function S:onUpdate(dt)
    local dx, dy = rm.input.mouseDelta()
    local wx, wy = rm.input.mouseWheel()
    print(string.format("w=%s space=%s released=%s shift=%s left=%s rightPressed=%s delta=%g,%g wheel=%g,%g",
        tostring(rm.input.isKeyDown("w")), tostring(rm.input.wasKeyPressed("Space")),
        tostring(rm.input.wasKeyReleased("E")), tostring(rm.input.isKeyDown("LeftShift")),
        tostring(rm.input.isMouseDown("Left")), tostring(rm.input.wasMousePressed("Right")), dx, dy, wx, wy))
end
return S)");
    stage.object("Reader", "input.lua");
    stage.start();

    rm::InputState state;
    state.setKey(rm::Key::E, true);
    state.beginFrame();
    state.setKey(rm::Key::W, true);
    state.setKey(rm::Key::Space, true);
    state.setKey(rm::Key::E, false);
    state.setMouseButton(rm::MouseButton::Left, true);
    state.setMouseButton(rm::MouseButton::Right, true);
    state.addMouseDelta({3.0f, -2.0f});
    state.addMouseWheel({0.0f, 1.0f});
    stage.world->update(kStep, &state);

    state.beginFrame();
    stage.world->update(kStep, &state);

    stage.world->update(kStep);

    CHECK(stage.printed() ==
          rm::test::Lines{"w=true space=true released=true shift=false left=true rightPressed=true "
                          "delta=3,-2 wheel=0,1",
                          "w=true space=false released=false shift=false left=true rightPressed=false "
                          "delta=0,0 wheel=0,0",
                          "w=false space=false released=false shift=false left=false rightPressed=false "
                          "delta=0,0 wheel=0,0"});
    CHECK(stage.errors().empty());
}

TEST_CASE("rm.input says which name it does not know", "[scripting][input]")
{
    rm::test::ScriptStage stage;
    stage.write("bad.lua", R"(
local S = {}
function S:onStart()
    print(select(2, pcall(rm.input.isKeyDown, "Banana")))
    print(select(2, pcall(rm.input.isMouseDown, "Fourth")))
end
return S)");
    stage.object("Reader", "bad.lua");
    stage.start();
    stage.world->update(kStep);

    const rm::test::Lines lines = stage.printed();
    REQUIRE(lines.size() == 2);
    CHECK_THAT(lines[0], ContainsSubstring("'Banana' is not a key name"));
    CHECK_THAT(lines[1], ContainsSubstring("'Fourth' is not a mouse button"));
}

TEST_CASE("rm.physics casts rays and spheres and returns what they hit", "[scripting][physics]")
{
    PhysicsStage stage;
    rm::GameObject ground = stage.ground();
    stage.write("cast.lua", R"(
local S = {}
function S:onUpdate(dt)
    local hit = rm.physics.raycast(Vec3(0, 5, 0), Vec3(0, -2, 0), 10)
    print(string.format("%s %.2f %.2f %.2f", hit.object.name, hit.distance, hit.point.y, hit.normal.y))
    print(tostring(rm.physics.raycast(Vec3(0, 5, 0), Vec3(0, -1, 0), 3)))
    print(tostring(rm.physics.raycast(Vec3(0, 5, 0), Vec3(0, -1, 0), 10, hit.object)))
    local sphere = rm.physics.sphereCast(Vec3(0, 5, 0), Vec3(0, -1, 0), 0.5, 10)
    print(string.format("%s %.2f", sphere.object.name, sphere.distance))
    print(select(2, pcall(rm.physics.raycast, Vec3(0, 0, 0), Vec3(0, 0, 0), 1)))
    print(select(2, pcall(rm.physics.raycast, Vec3(0, 0, 0), Vec3(0, 1, 0), 0)))
    print(select(2, pcall(rm.physics.sphereCast, Vec3(0, 0, 0), Vec3(0, 1, 0), 0, 1)))
end
return S)");
    stage.object("Caster", "cast.lua");
    stage.startWithPhysics();
    stage.run(0.1f);
    const rm::test::Lines lines = stage.printed();
    REQUIRE(lines.size() >= 7);
    const std::size_t at = 0;
    CHECK(lines[at] == "Ground 4.50 0.50 1.00");
    CHECK(lines[at + 1] == "nil");
    CHECK(lines[at + 2] == "nil");
    CHECK(lines[at + 3] == "Ground 4.00");
    CHECK_THAT(lines[at + 4], ContainsSubstring("direction that is not zero"));
    CHECK_THAT(lines[at + 5], ContainsSubstring("maximum distance above zero"));
    CHECK_THAT(lines[at + 6], ContainsSubstring("radius above zero"));
}

TEST_CASE("rm.physics drives a character and tells where it stands", "[scripting][physics]")
{
    PhysicsStage stage;
    stage.ground();
    stage.write("walker.lua", R"(
local S = {}
function S:onFixedUpdate(dt)
    S.state = rm.physics.getCharacterState(self.gameObject)
    rm.physics.setCharacterInput(self.gameObject, Vec3(0, 0, -2))
end
function S:onUpdate(dt)
    print(S.state and tostring(S.state.onGround) or "unknown")
end
return S)");
    rm::GameObject walker = stage.object("Walker", "walker.lua");
    walker.getTransform().position = {0.0f, 0.5f, 0.0f};
    walker.addComponent<rm::CharacterControllerComponent>();
    stage.startWithPhysics();
    stage.run(1.5f);

    CHECK(walker.getTransform().position.z < -1.5f);
    REQUIRE_FALSE(stage.printed().empty());
    CHECK(stage.printed().back() == "true");
    CHECK(stage.errors().empty());
}

TEST_CASE("rm.physics names the object that is not a character and the missing physics", "[scripting][physics]")
{
    PhysicsStage stage;
    stage.write("plain.lua", R"(
local S = {}
function S:onStart()
    print(select(2, pcall(rm.physics.setCharacterInput, self.gameObject, Vec3(0, 0, 1))))
    print(select(2, pcall(rm.physics.getCharacterState, self.gameObject)))
end
return S)");
    stage.object("Plain", "plain.lua");
    stage.startWithPhysics();
    stage.world->update(kStep);
    const rm::test::Lines lines = stage.printed();
    REQUIRE(lines.size() == 2);
    CHECK_THAT(lines[0], ContainsSubstring("'Plain' has no CharacterController component"));
    CHECK_THAT(lines[1], ContainsSubstring("'Plain' has no CharacterController component"));

    rm::test::ScriptStage without;
    without.write("nophysics.lua", R"(
local S = {}
function S:onStart()
    print(select(2, pcall(rm.physics.raycast, Vec3(0, 0, 0), Vec3(0, -1, 0), 5)))
    print(select(2, pcall(rm.audio.setBusVolume, "Music", 0.5)))
end
return S)");
    without.object("Lonely", "nophysics.lua");
    without.start();
    without.world->update(kStep);
    const rm::test::Lines missing = without.printed();
    REQUIRE(missing.size() == 2);
    CHECK_THAT(missing[0], ContainsSubstring("physics is not running"));
    CHECK_THAT(missing[1], ContainsSubstring("audio is not running"));
}

TEST_CASE("A trigger and the body that falls through it each hear about the other", "[scripting][physics]")
{
    PhysicsStage stage;
    stage.ground();
    stage.write("touch.lua", R"(
local S = {}
function S:onTriggerEnter(other) print(self.gameObject.name .. " enter " .. other.name) end
function S:onTriggerExit(other) print(self.gameObject.name .. " exit " .. other.name) end
return S)");
    rm::GameObject zone = stage.object("Zone", "touch.lua");
    zone.getTransform().position = {0.0f, 3.0f, 0.0f};
    zone.addComponent<rm::ColliderComponent>(rm::ColliderComponent{.size = {4.0f, 2.0f, 4.0f}, .isTrigger = true});
    rm::GameObject crate = stage.object("Crate", "touch.lua");
    crate.getTransform().position = {0.0f, 8.0f, 0.0f};
    crate.addComponent<rm::ColliderComponent>();
    crate.addComponent<rm::RigidBodyComponent>();
    stage.startWithPhysics();
    stage.run(3.0f);

    CHECK(stage.printed() ==
          rm::test::Lines{"Zone enter Crate", "Crate enter Zone", "Zone exit Crate", "Crate exit Zone"});
    CHECK(stage.errors().empty());
}

TEST_CASE("Two bodies that land on each other get a collision enter, and only scripts that have the callback",
          "[scripting][physics]")
{
    PhysicsStage stage;
    stage.write("bump.lua", R"(
local S = {}
function S:onCollisionEnter(other) print(self.gameObject.name .. " hit " .. other.name) end
return S)");
    stage.write("quiet.lua", "local S = {}\nreturn S");
    rm::GameObject ground = stage.object("Ground", "quiet.lua");
    ground.addComponent<rm::ShapeComponent>(
        rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Box, .size = {8.0f, 0.5f, 8.0f}});
    rm::GameObject crate = stage.object("Crate", "bump.lua");
    crate.getTransform().position = {0.0f, 3.0f, 0.0f};
    crate.addComponent<rm::ColliderComponent>();
    crate.addComponent<rm::RigidBodyComponent>();
    stage.startWithPhysics();
    stage.run(4.0f);

    CHECK(stage.printed() == rm::test::Lines{"Crate hit Ground"});
    CHECK(stage.errors().empty());
}

TEST_CASE("A physics callback that fails stops only its own script", "[scripting][physics]")
{
    PhysicsStage stage;
    stage.ground();
    stage.write("broken.lua", "local S = {}\nfunction S:onCollisionEnter(other) error('boom') end\nreturn S");
    stage.write("fine.lua",
                "local S = {}\nfunction S:onCollisionEnter(other) print('fine ' .. other.name) end\nreturn S");
    rm::GameObject broken = stage.object("Broken", "broken.lua");
    broken.getTransform().position = {-2.0f, 2.0f, 0.0f};
    broken.addComponent<rm::ColliderComponent>();
    broken.addComponent<rm::RigidBodyComponent>();
    rm::GameObject fine = stage.object("Fine", "fine.lua");
    fine.getTransform().position = {2.0f, 2.0f, 0.0f};
    fine.addComponent<rm::ColliderComponent>();
    fine.addComponent<rm::RigidBodyComponent>();
    stage.startWithPhysics();
    stage.run(3.0f);

    CHECK(contains(stage.printed(), "fine Ground"));
    CHECK_THAT(stage.errors(), ContainsSubstring("boom"));
    CHECK_THAT(stage.errors(), ContainsSubstring("onCollisionEnter of 'Broken' failed"));
}

namespace
{

// A tone file and a camera to listen from; scripts run with an audio world that mixes without a sound device.
struct AudioStage : rm::test::ScriptStage
{
    rm::ResourceRegistry resources;
    rm::AudioWorld audio{resources, rm::AudioOutput::None};
    rm::Guid tone;

    AudioStage()
    {
        tone = rm::test::addTone(resources, project.path(), "tone.wav", 1.0);
        scene.createGameObject("Camera").addComponent<rm::CameraComponent>();
    }

    // An object that runs `script` and has an Audio Source that does not start by itself.
    rm::GameObject speaker(const std::string& script)
    {
        rm::GameObject object = this->object("Speaker", script);
        object.addComponent<rm::AudioSourceComponent>(
            rm::AudioSourceComponent{.sound = tone, .loop = true, .playOnStart = false});
        return object;
    }

    void startAudio()
    {
        audio.update(scene);
        start({.audio = &audio});
    }

    // The loudest sample of 0.2 s, after a block that lets changes settle.
    float peak()
    {
        std::vector<float> samples(9600 * 2);
        audio.mix(samples);
        audio.mix(samples);
        float loudest = 0.0f;
        for (const float sample : samples)
        {
            loudest = std::max(loudest, std::abs(sample));
        }
        return loudest;
    }
};

} // namespace

TEST_CASE("rm.audio plays and stops an Audio Source", "[scripting][audio]")
{
    AudioStage stage;
    stage.write("speak.lua", R"(
local S = {}
function S:onStart() print(tostring(rm.audio.isPlaying(self.gameObject))) end
function S:onUpdate(dt)
    if not S.played then
        S.played = true
        rm.audio.play(self.gameObject)
        print(tostring(rm.audio.isPlaying(self.gameObject)))
    else
        rm.audio.stop(self.gameObject)
        print(tostring(rm.audio.isPlaying(self.gameObject)))
    end
end
return S)");
    const rm::GameObject speaker = stage.speaker("speak.lua");
    stage.startAudio();

    stage.world->update(kStep);
    CHECK(stage.audio.isPlaying(speaker.guid()));
    CHECK(stage.peak() > 0.05f);

    stage.world->update(kStep);
    CHECK_FALSE(stage.audio.isPlaying(speaker.guid()));
    CHECK(stage.peak() < 0.001f);
    CHECK(stage.printed() == rm::test::Lines{"false", "true", "false"});
    CHECK(stage.errors().empty());
}

TEST_CASE("rm.audio plays one-shots and sets the volume of buses", "[scripting][audio]")
{
    AudioStage stage;
    stage.write("oneshot.lua", R"(
local S = { properties = { sound = "" } }
function S:onStart()
    rm.audio.playOneShot(self.properties.sound, Vec3(0, 0, -1))
    rm.audio.setBusVolume("effects", 0.25)
    print(rm.audio.getBusVolume("Effects") .. " " .. rm.audio.getBusVolume("MASTER"))
end
return S)");
    stage.object("Shooter", "oneshot.lua", {{"sound", stage.tone.toString()}});
    stage.startAudio();
    stage.world->update(kStep);

    CHECK(stage.printed() == rm::test::Lines{"0.25 1.0"});
    const float quiet = stage.peak();
    CHECK(quiet > 0.005f);
    stage.audio.setBusVolume(rm::AudioBus::Effects, 1.0f);
    CHECK(stage.peak() > quiet * 2.0f);
    CHECK(stage.errors().empty());
}

TEST_CASE("rm.audio refuses what it cannot play", "[scripting][audio]")
{
    AudioStage stage;
    std::string script = R"(
local S = {}
function S:onStart()
    local silent = rm.scene.find("Camera")
    print(select(2, pcall(rm.audio.play, silent)))
    print(select(2, pcall(rm.audio.playOneShot, "not a guid", Vec3(0, 0, 0))))
    print(select(2, pcall(rm.audio.playOneShot, "TONE", Vec3(0, 0, 0), -1)))
    print(select(2, pcall(rm.audio.setBusVolume, "Bass", 1)))
end
return S)";
    script.replace(script.find("TONE"), 4, stage.tone.toString());
    stage.write("refuse.lua", script);
    stage.speaker("refuse.lua");
    stage.startAudio();
    stage.world->update(kStep);

    const rm::test::Lines lines = stage.printed();
    REQUIRE(lines.size() == 4);
    CHECK_THAT(lines[0], ContainsSubstring("'Camera' has no AudioSource component"));
    CHECK_THAT(lines[1], ContainsSubstring("by its GUID as text"));
    CHECK_THAT(lines[2], ContainsSubstring("a volume is a number from 0 up"));
    CHECK_THAT(lines[3], ContainsSubstring("'Bass' is not a bus"));
}
TEST_CASE("rm.events calls listeners in the order they were added, with the arguments of the emit",
          "[scripting][events]")
{
    rm::test::ScriptStage stage;
    stage.write("listener.lua", R"(
local S = {}
function S:onStart()
    rm.events.on("ping", function(a, b) print(self.gameObject.name .. " " .. tostring(a) .. " " .. tostring(b)) end)
end
return S)");
    stage.write("sender.lua", R"(
local S = {}
function S:onUpdate(dt)
    rm.events.emit("ping", 1, "two")
    rm.events.emit("other")
    rm.events.emit("ping")
end
return S)");
    stage.object("First", "listener.lua");
    stage.object("Second", "listener.lua");
    stage.object("Sender", "sender.lua");
    stage.start();
    stage.world->update(kStep);
    CHECK(stage.printed() == rm::test::Lines{"First 1 two", "Second 1 two", "First nil nil", "Second nil nil"});
    CHECK(stage.errors().empty());
}

TEST_CASE("A listener can be removed, and goes with its object", "[scripting][events]")
{
    rm::test::ScriptStage stage;
    stage.write("once.lua", R"(
local S = {}
function S:onStart()
    local id
    id = rm.events.on("hit", function() print("once") ; rm.events.off(id) end)
end
return S)");
    stage.write("gone.lua", R"(
local S = {}
function S:onStart()
    rm.events.on("hit", function() print("gone") end)
end
return S)");
    stage.write("sender.lua", "local S = {}\nfunction S:onUpdate(dt) rm.events.emit('hit') end\nreturn S");
    stage.object("Once", "once.lua");
    rm::GameObject gone = stage.object("Gone", "gone.lua");
    stage.object("Sender", "sender.lua");
    stage.start();
    stage.world->update(kStep);
    CHECK(stage.printed() == rm::test::Lines{"once", "gone"});

    gone.destroy();
    stage.world->update(kStep);
    CHECK(stage.printed() == rm::test::Lines{"once", "gone"});

    gone = stage.object("Gone again", "gone.lua");
    gone.setActive(false);
    stage.world->update(kStep);
    CHECK(stage.printed() == rm::test::Lines{"once", "gone"});
    CHECK(stage.errors().empty());
}

TEST_CASE("A listener that fails stops its own script and not the one that emitted", "[scripting][events]")
{
    rm::test::ScriptStage stage;
    stage.write("bad.lua", R"(
local S = {}
function S:onStart() rm.events.on("go", function() error("listener broke") end) end
function S:onUpdate(dt) print("bad update") end
return S)");
    stage.write("good.lua", R"(
local S = {}
function S:onStart() rm.events.on("go", function() print("good heard") end) end
return S)");
    stage.write("sender.lua", R"(
local S = {}
function S:onUpdate(dt)
    rm.events.emit("go")
    print("sender went on")
end
return S)");
    stage.object("Bad", "bad.lua");
    stage.object("Good", "good.lua");
    stage.object("Sender", "sender.lua");
    stage.start();
    stage.world->update(kStep);
    stage.world->update(kStep);

    CHECK(stage.printed() ==
          rm::test::Lines{"bad update", "good heard", "sender went on", "good heard", "sender went on"});
    CHECK_THAT(stage.errors(), ContainsSubstring("listener broke"));
    CHECK_THAT(stage.errors(), ContainsSubstring("'Bad'"));
}

TEST_CASE("Listeners that keep emitting to each other end with an error instead of a crash", "[scripting][events]")
{
    rm::test::ScriptStage stage;
    stage.write("loop.lua", R"(
local S = {}
function S:onStart() rm.events.on("again", function() rm.events.emit("again") end) end
function S:onUpdate(dt) rm.events.emit("again") print("returned") end
return S)");
    stage.object("Loop", "loop.lua");
    stage.start();
    stage.world->update(kStep);
    CHECK(stage.printed() == rm::test::Lines{"returned"});
    CHECK_THAT(stage.errors(), ContainsSubstring("nested too deeply"));
}

TEST_CASE("rm.events.on needs a running callback and a name", "[scripting][events]")
{
    rm::test::ScriptStage stage;
    stage.write("late.lua", R"(
local S = {}
function S:onStart()
    print(select(2, pcall(rm.events.on, "", function() end)))
end
return S)");
    stage.write("toplevel.lua", "rm.events.on('x', function() end)\nreturn {}");
    stage.object("Late", "late.lua");
    stage.object("Top", "toplevel.lua");
    stage.start();
    stage.world->update(kStep);

    CHECK_THAT(stage.printed().front(), ContainsSubstring("an event needs a name"));
    CHECK_THAT(stage.errors(), ContainsSubstring("can only be called while a callback of a script runs"));
}

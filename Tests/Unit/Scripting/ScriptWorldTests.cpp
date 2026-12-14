// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Scripting/ScriptWorldTests.cpp
//  Description: Unit tests for the script world: the callbacks and their order, an error disabling only its own
//               instance, the sandbox, the exposed settings, the API and the time limit. Output is read from the log,
//               which is where `print` goes.
// =====================================================================================================================

#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/ScriptComponents.h"
#include "Engine/Scripting/ScriptInfo.h"
#include "Engine/Scripting/ScriptWorld.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Tests/TestUtilities.h"
#include "Tests/Unit/Scripting/ScriptStage.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/vec3.hpp>

#include <filesystem>
#include <string>

TEST_CASE("Lua saves are bounded and survive a new world without touching adjacent slots", "[scripting][save]")
{
    rm::test::ScriptStage stage;
    const auto saves = stage.project.path() / "private";
    stage.write("book.lua", R"(
return {onStart=function()
    assert(rm.save.read(0)==nil and rm.save.read(4)==nil)
    assert(not rm.save.write(4,"invalid"))
    assert(not rm.save.write(1,""))
    if rm.save.read(1)=="" then
        assert(rm.save.write(1,"first"))
        assert(rm.save.write(1,"second"))
        assert(not rm.save.write(1,string.rep("x",65537)))
    end
    assert(not rm.save.erase(4,"second"))
    assert(not rm.save.erase(1,"first"))
    assert(rm.save.write(2,"test"))
    assert(rm.save.erase(2,"test"))
    assert(not rm.save.erase(2,"test"))
    assert(rm.save.read(2)=="")
    print(rm.save.read(1))
end})");
    stage.object("Book", "book.lua");
    stage.start({.saveDirectory = saves});
    stage.world->update(0.016f);
    stage.world.reset();
    stage.start({.saveDirectory = saves});
    stage.world->update(0.016f);
    CHECK(stage.errors().empty());
    CHECK(stage.printed() == rm::test::Lines{"second", "second"});
}

TEST_CASE("Callbacks run in order: create, start, update, fixed update, destroy", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("trace.lua", R"(
local S = {}
function S:onCreate() print("create") end
function S:onStart() print("start") end
function S:onUpdate(dt) print("update") end
function S:onFixedUpdate(dt) print("fixed") end
function S:onDestroy() print("destroy") end
return S)");
    rm::GameObject thing = stage.object("Thing", "trace.lua");
    stage.start();

    stage.world->fixedUpdate(0.02f); // nothing has started yet
    CHECK(stage.printed().empty());
    stage.world->update(0.1f);
    stage.world->update(0.1f);
    stage.world->fixedUpdate(0.02f);
    CHECK(stage.printed() == rm::test::Lines{"create", "start", "update", "update", "fixed"});

    thing.destroy();
    stage.world->update(0.1f);
    CHECK(stage.printed().back() == "destroy");
    stage.world->update(0.1f);
    CHECK(stage.printed().size() == 6);
    CHECK(stage.errors().empty());
}

TEST_CASE("The scripts end when the world does", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("trace.lua", R"(
local S = {}
function S:onDestroy() print("destroy " .. self.gameObject.name) end
return S)");
    stage.object("One", "trace.lua");
    stage.object("Two", "trace.lua");
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.printed().empty());
    stage.world.reset();
    CHECK(stage.printed().size() == 2);
}

TEST_CASE("An inactive object gets no callbacks, and gets them again when it is active", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("trace.lua", "local S = {}\nfunction S:onUpdate(dt) print('update') end\nreturn S");
    rm::GameObject thing = stage.object("Thing", "trace.lua");
    thing.setActive(false);
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.printed().empty());
    thing.setActive(true);
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"update"});
}

TEST_CASE("An error disables only the instance that raised it", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("bad.lua", R"(
local S = {}
function S:onUpdate(dt)
    print("bad update")
    error("boom")
end
return S)");
    stage.write("good.lua", "local S = {}\nfunction S:onUpdate(dt) print('good update') end\nreturn S");
    stage.object("Bad", "bad.lua");
    stage.object("Good", "good.lua");
    stage.start();
    stage.world->update(0.1f);
    stage.world->update(0.1f);

    CHECK(stage.printed() == rm::test::Lines{"bad update", "good update", "good update"});
    const std::string errors = stage.errors();
    CHECK(errors.find("boom") != std::string::npos);
    CHECK(errors.find("bad.lua:5") != std::string::npos);
    CHECK(errors.find("'Bad'") != std::string::npos);
    CHECK(stage.log.countAtLeast(rm::LogLevel::Error) == 1);
}

TEST_CASE("A script that cannot be loaded is reported once and leaves the rest running", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("syntax.lua", "local S = {\nreturn S");
    stage.write("notatable.lua", "return 5");
    stage.write("good.lua", "local S = {}\nfunction S:onUpdate(dt) print('good') end\nreturn S");
    stage.object("A", "syntax.lua");
    stage.object("B", "syntax.lua");
    stage.object("C", "notatable.lua");
    stage.object("D", "missing.lua");
    stage.object("E", "good.lua");
    stage.start();
    stage.world->update(0.1f);
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"good", "good"});
    CHECK(stage.log.countAtLeast(rm::LogLevel::Error) == 3);
    CHECK(stage.errors().find("syntax.lua") != std::string::npos);
    CHECK(stage.errors().find("must return a table") != std::string::npos);
}

TEST_CASE("The sandbox has no os, io or file loading, and require reads only the scripts folder", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("helper.lua", "return { value = 42 }");
    stage.write("probe.lua", R"(
local S = {}
function S:onStart()
    print(tostring(os) .. " " .. tostring(io) .. " " .. tostring(dofile) .. " " .. tostring(loadfile) .. " " .. tostring(debug))
    print(require("helper").value)
    print(tostring((pcall(require, "../secret"))))
    print(tostring((pcall(require, "C:/Windows/win"))))
    print(tostring((pcall(require, "missing"))))
    print(tostring(load(string.dump(function() end)) == nil))
    print(load("return 7")())
end
return S)");
    stage.object("Probe", "probe.lua");
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"nil nil nil nil nil", "42", "false", "false", "false", "true", "7"});
    CHECK(stage.errors().empty());
}

TEST_CASE("A script path cannot leave the scripts folder", "[scripting]")
{
    const std::filesystem::path root = "C:/Project";
    CHECK(rm::resolveScriptPath(root, "Scripts/Lua/door.lua"));
    CHECK(rm::resolveScriptPath(root, "Scripts/Lua/doors/door.lua"));
    CHECK_FALSE(rm::resolveScriptPath(root, ""));
    CHECK_FALSE(rm::resolveScriptPath(root, "Scripts/Lua/../../secret.lua"));
    CHECK_FALSE(rm::resolveScriptPath(root, "Assets/door.lua"));
    CHECK_FALSE(rm::resolveScriptPath(root, "C:/Windows/door.lua"));
    CHECK_FALSE(rm::resolveScriptPath(root, "Scripts/Lua/door.txt"));
}

TEST_CASE("Settings come from the script and are overridden by the object", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("door.lua", R"(
local S = { properties = { speed = 5.0, label = "x", open = false } }
function S:onStart()
    local p = self.properties
    print(tostring(p.speed) .. " " .. p.label .. " " .. tostring(p.open))
end
return S)");
    stage.object("Plain", "door.lua");
    stage.object("Tuned", "door.lua", {{"speed", 8.0}, {"open", true}});
    // A value of another type than the script declares is ignored, as is one the script does not declare.
    stage.object("Wrong", "door.lua", {{"label", 3.0}, {"unknown", true}});
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"5.0 x false", "8.0 x true", "5.0 x false"});

    const rm::Result<rm::ScriptInfo> info = rm::readScriptInfo(stage.project.path(), "Scripts/Lua/door.lua");
    REQUIRE(info);
    REQUIRE(info->properties.size() == 3);
    CHECK(info->properties[0].name == "label");
    CHECK(std::get<std::string>(info->properties[0].defaultValue) == "x");
    CHECK(info->properties[1].name == "open");
    CHECK(std::get<bool>(info->properties[1].defaultValue) == false);
    CHECK(info->properties[2].name == "speed");
    CHECK(std::get<double>(info->properties[2].defaultValue) == 5.0);
}

TEST_CASE("A script and its settings are saved with the scene and loaded back", "[scripting][serialization]")
{
    rm::test::ScriptStage stage;
    stage.object("Door", "door.lua", {{"speed", 8.5}, {"label", "front"}, {"open", true}});
    const std::string text = rm::serializeScene(stage.scene, stage.registry);

    rm::Scene loaded;
    REQUIRE(rm::deserializeScene(text, "test", stage.registry, loaded));
    REQUIRE(loaded.rootObjects().size() == 1);
    const rm::GameObject door = loaded.findByGuid(loaded.rootObjects().front());
    const auto& component = door.getComponent<rm::ScriptComponent>();
    CHECK(component.script == "Scripts/Lua/door.lua");
    REQUIRE(component.values.size() == 3);
    CHECK(std::get<double>(component.values.at("speed")) == 8.5);
    CHECK(std::get<std::string>(component.values.at("label")) == "front");
    CHECK(std::get<bool>(component.values.at("open")) == true);
    CHECK(rm::serializeScene(loaded, stage.registry) == text);
}

TEST_CASE("A script moves its object and reads its name", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("move.lua", R"(
local S = {}
function S:onStart()
    local t = self.gameObject:getTransform()
    t.position = Vec3(1, 2, 3)
    t.rotation = Quat.fromEuler(0, 90, 0)
    t.scale = t.position * 2
    print(self.gameObject.name .. " " .. tostring(t.position))
    self.gameObject.name = "Moved"
end
function S:onUpdate(dt)
    local p = self.gameObject:getTransform().position
    self.gameObject:getTransform().position = p + Vec3(0, dt, 0)
end
return S)");
    rm::GameObject thing = stage.object("Thing", "move.lua");
    stage.start();
    stage.world->update(0.5f);
    CHECK(stage.printed() == rm::test::Lines{"Thing Vec3(1, 2, 3)"});
    CHECK(thing.name() == "Moved");
    const glm::vec3 position = thing.getTransform().position;
    CHECK(position.x == Catch::Approx(1.0f));
    CHECK(position.y == Catch::Approx(2.5f));
    CHECK(position.z == Catch::Approx(3.0f));
    CHECK(thing.getTransform().scale.z == Catch::Approx(6.0f));
    CHECK(thing.getTransform().rotation.y == Catch::Approx(0.70710678f));
    CHECK(stage.errors().empty());
}

TEST_CASE("Scripts find and destroy objects through GUID-backed references", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("seek.lua", R"(
local S = {}
function S:onStart()
    local target = rm.scene.find("Target")
    print(tostring(target) .. " " .. tostring(rm.scene.find("Nobody")))
    print(tostring(rm.scene.findByGuid(target.guid) == target))
    S.target = target
    target:destroy()
    print(tostring(target:isValid()))
end
function S:onUpdate(dt)
    local ok, message = pcall(function() return S.target.name end)
    print(tostring(ok) .. " " .. message)
end
return S)");
    stage.object("Seeker", "seek.lua");
    stage.scene.createGameObject("Target");
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.printed() ==
          rm::test::Lines{"GameObject(Target) nil", "true", "false", "false the object was destroyed"});
    CHECK(stage.errors().empty());
}

TEST_CASE("Component properties are read and set by name and checked like in the editor", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("props.lua", R"(
local S = {}
function S:onStart()
    local o = self.gameObject
    print(tostring(o:hasComponent("Light")) .. " " .. tostring(o:hasComponent("Camera")))
    o:setProperty("Light", "intensity", 2.5)
    print(tostring(o:getProperty("Light", "intensity")))
    print(tostring((pcall(o.setProperty, o, "Light", "intensity", -1))))
    print(tostring(o:getProperty("Light", "intensity")))
    print(tostring((pcall(o.setProperty, o, "Light", "intensity", "bright"))))
    print(tostring((pcall(o.getProperty, o, "Light", "nope"))))
    print(tostring((pcall(o.getProperty, o, "Camera", "primary"))))
    print(tostring((pcall(o.getProperty, o, "Nothing", "x"))))
end
return S)");
    rm::GameObject thing = stage.object("Lamp", "props.lua");
    thing.addComponent<rm::LightComponent>();
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"true false", "2.5", "false", "2.5", "false", "false", "false", "false"});
    CHECK(thing.getComponent<rm::LightComponent>().intensity == Catch::Approx(2.5f));
    CHECK(stage.errors().empty());
}

TEST_CASE("A callback that runs too long is stopped", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("spin.lua", "local S = {}\nfunction S:onUpdate(dt) while true do end end\nreturn S");
    stage.write("good.lua", "local S = {}\nfunction S:onUpdate(dt) print('good') end\nreturn S");
    stage.object("Spin", "spin.lua");
    stage.object("Good", "good.lua");
    stage.start();
    stage.world->update(0.1f);
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"good", "good"});
    CHECK(stage.errors().find("without finishing") != std::string::npos);
}

TEST_CASE("A loop that catches the time limit error is stopped too", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("stubborn.lua", "local S = {}\nfunction S:onUpdate(dt) while true do pcall(function() while true do "
                                "end end) end end\nreturn S");
    stage.object("Stubborn", "stubborn.lua");
    stage.start();
    stage.world->update(0.1f);
    CHECK(stage.errors().find("without finishing") != std::string::npos);
}

TEST_CASE("Changing the script of an object ends the old instance and makes a new one", "[scripting]")
{
    rm::test::ScriptStage stage;
    stage.write(
        "a.lua",
        "local S = {}\nfunction S:onStart() print('start a') end\nfunction S:onDestroy() print('end a') end\nreturn S");
    stage.write("b.lua", "local S = {}\nfunction S:onStart() print('start b') end\nreturn S");
    rm::GameObject thing = stage.object("Thing", "a.lua");
    stage.start();
    stage.world->update(0.1f);
    thing.getComponent<rm::ScriptComponent>().script = "Scripts/Lua/b.lua";
    stage.world->update(0.1f);
    CHECK(stage.printed() == rm::test::Lines{"start a", "end a", "start b"});
}

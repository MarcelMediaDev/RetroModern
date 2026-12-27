// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Scripting/ScriptSceneTests.cpp
//  Description: Unit tests for the parts of the scripting API that change or look at the scene as a whole: making
//               objects and components, cloning, the spawn limit, rm.player and rm.log.
// =====================================================================================================================

#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Tests/Unit/Scripting/ScriptStage.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using Catch::Matchers::ContainsSubstring;

namespace
{

constexpr float kStep = 1.0f / 60.0f;

} // namespace

TEST_CASE("A script makes an object and adds and removes components on it", "[scripting][scene]")
{
    rm::test::ScriptStage stage;
    stage.write("maker.lua", R"(
local S = {}
function S:onStart()
    local lamp = rm.scene.create("Lamp")
    print(lamp.name .. " " .. tostring(lamp:hasComponent("Light")))
    lamp:addComponent("Light")
    lamp:setProperty("Light", "intensity", 3)
    print(tostring(lamp:hasComponent("Light")) .. " " .. tostring(lamp:getProperty("Light", "intensity")))
    print(select(2, pcall(lamp.addComponent, lamp, "Light")))
    print(select(2, pcall(lamp.addComponent, lamp, "Transform")))
    print(select(2, pcall(lamp.removeComponent, lamp, "Metadata")))
    print(select(2, pcall(lamp.removeComponent, lamp, "Camera")))
    print(select(2, pcall(lamp.addComponent, lamp, "Nope")))
    lamp:removeComponent("Light")
    print(tostring(lamp:hasComponent("Light")))
end
return S)");
    stage.object("Maker", "maker.lua");
    stage.start();
    stage.world->update(kStep);

    const rm::test::Lines lines = stage.printed();
    REQUIRE(lines.size() == 8);
    CHECK(lines[0] == "Lamp false");
    CHECK(lines[1] == "true 3.0");
    CHECK_THAT(lines[2], ContainsSubstring("already has a Light component"));
    CHECK_THAT(lines[3], ContainsSubstring("belongs to every object"));
    CHECK_THAT(lines[4], ContainsSubstring("belongs to every object"));
    CHECK_THAT(lines[5], ContainsSubstring("has no Camera component"));
    CHECK_THAT(lines[6], ContainsSubstring("there is no component named 'Nope'"));
    CHECK(lines[7] == "false");
    CHECK(stage.errors().empty());
}

TEST_CASE("A clone is a copy of an object and its children that is active and starts its own script",
          "[scripting][scene]")
{
    rm::test::ScriptStage stage;
    stage.write("spawner.lua", R"(
local S = {}
function S:onStart()
    local template = rm.scene.find("Template")
    local copy = template:clone(Vec3(1, 2, 3))
    print(copy.name .. " " .. tostring(copy.active) .. " " .. tostring(copy:getTransform().position) .. " " ..
        #copy:getChildren() .. " " .. tostring(copy:getParent()))
    print(tostring(copy == template) .. " " .. tostring(template.active) .. " " .. tostring(copy:hasComponent("Light")))
end
return S)");
    stage.write("hello.lua",
                "local S = {}\nfunction S:onStart() print('hello ' .. self.gameObject.name) end\nreturn S");
    stage.object("Spawner", "spawner.lua");
    rm::GameObject original = stage.object("Template", "hello.lua");
    original.setActive(false);
    original.addComponent<rm::LightComponent>();
    stage.scene.createGameObject("Part").setParent(original);
    stage.start();

    stage.world->update(kStep);
    CHECK(stage.printed() == rm::test::Lines{"Template true Vec3(1, 2, 3) 1 nil", "false false true"});
    stage.world->update(kStep);
    CHECK(stage.printed() ==
          rm::test::Lines{"Template true Vec3(1, 2, 3) 1 nil", "false false true", "hello Template"});
    CHECK(stage.errors().empty());

    int templates = 0;
    for (const rm::Guid& root : stage.scene.rootObjects())
    {
        templates += stage.scene.findByGuid(root).name() == "Template" ? 1 : 0;
    }
    CHECK(templates == 2);
}

TEST_CASE("A clone can be turned, and what it cannot be made from is refused", "[scripting][scene]")
{
    rm::test::ScriptStage stage;
    stage.write("odd.lua", R"(
local S = {}
function S:onStart()
    local crate = rm.scene.find("Crate")
    local turned = crate:clone(Vec3(0, 0, 0), Quat.fromEuler(0, 90, 0))
    print(string.format("%.2f", turned:getTransform().rotation.y))
    print(select(2, pcall(crate.clone, crate, Vec3(0 / 0, 0, 0))))
    print(select(2, pcall(rm.scene.find("Folder").clone, rm.scene.find("Folder"), Vec3(1, 0, 0))))
    local gone = rm.scene.create("Gone")
    gone:destroy()
    print(select(2, pcall(gone.clone, gone)))
end
return S)");
    stage.object("Odd", "odd.lua");
    stage.scene.createGameObject("Crate");
    stage.scene.createFolder("Folder");
    stage.start();
    stage.world->update(kStep);

    const rm::test::Lines lines = stage.printed();
    REQUIRE(lines.size() == 4);
    CHECK(lines[0] == "0.71");
    CHECK_THAT(lines[1], ContainsSubstring("a position of numbers"));
    CHECK_THAT(lines[2], ContainsSubstring("is a folder and has no position"));
    CHECK_THAT(lines[3], ContainsSubstring("the object was destroyed"));
}

TEST_CASE("Scripts can make only so many objects in one frame, and the count starts again each frame",
          "[scripting][scene]")
{
    rm::test::ScriptStage stage;
    stage.write("flood.lua", R"(
local S = {}
function S:onUpdate(dt)
    local seed = rm.scene.find("Seed")
    local made = 0
    local ok, message = pcall(function()
        for i = 1, 1001 do
            seed:clone()
            made = made + 1
        end
    end)
    print(made .. " " .. tostring(ok) .. " " .. tostring(message))
end
return S)");
    stage.object("Flood", "flood.lua");
    stage.scene.createGameObject("Seed");
    stage.start();
    stage.world->update(kStep);
    stage.world->update(kStep);

    const rm::test::Lines lines = stage.printed();
    REQUIRE(lines.size() == 2);
    for (const std::string& line : lines)
    {
        CHECK_THAT(line, ContainsSubstring("1000 false"));
        CHECK_THAT(line, ContainsSubstring("at most 1000 objects in one frame"));
    }
    CHECK(stage.scene.rootObjects().size() == 2002);
}

TEST_CASE("rm.player finds the player and where it looks", "[scripting][scene]")
{
    rm::test::ScriptStage stage;
    stage.write("watch.lua", R"(
local S = {}
function S:onUpdate(dt)
    local player = rm.player.get()
    local look = rm.player.lookDirection()
    if player == nil then
        print("no player " .. tostring(look))
    else
        print(string.format("%s %.2f %.2f %.2f", player.name, look.x, look.y, look.z))
    end
end
return S)");
    stage.object("Watcher", "watch.lua");
    stage.start();
    stage.world->update(kStep);

    rm::GameObject hero = stage.scene.createGameObject("Hero");
    hero.addComponent<rm::PlayerControllerComponent>();
    stage.world->update(kStep);

    hero.addComponent<rm::PlayerStateComponent>(
        rm::PlayerStateComponent{.started = true, .yaw = glm::half_pi<float>(), .pitch = 0.0f});
    stage.world->update(kStep);

    hero.setActive(false);
    stage.world->update(kStep);

    CHECK(stage.printed() ==
          rm::test::Lines{"no player nil", "Hero 0.00 0.00 -1.00", "Hero -1.00 0.00 -0.00", "no player nil"});
    CHECK(stage.errors().empty());
}

TEST_CASE("rm.log writes to the Console at its level and does not stop the script", "[scripting][scene]")
{
    rm::test::ScriptStage stage;
    stage.write("talk.lua", R"(
local S = {}
function S:onUpdate(dt)
    rm.log.info("a", 1, true)
    rm.log.warn("careful", nil)
    rm.log.error("broken")
end
return S)");
    stage.object("Talker", "talk.lua");
    stage.start();
    stage.world->update(kStep);
    stage.world->update(kStep);

    const auto count = [&stage](rm::LogLevel level, const std::string& text)
    {
        return std::ranges::count_if(
            stage.log.messages, [&](const rm::test::CapturedMessage& message)
            { return message.category == "Script" && message.level == level && message.text == text; });
    };
    CHECK(count(rm::LogLevel::Info, "a\t1\ttrue") == 2);
    CHECK(count(rm::LogLevel::Warn, "careful\tnil") == 2);
    CHECK(count(rm::LogLevel::Error, "broken") == 2);
}

TEST_CASE("An object made by a script runs the script it is given from the next frame", "[scripting][scene]")
{
    rm::test::ScriptStage stage;
    stage.write("hello.lua",
                "local S = {}\nfunction S:onStart() print('hello ' .. self.gameObject.name) end\nreturn S");
    stage.write("make.lua", R"(
local S = {}
function S:onStart()
    local child = rm.scene.create("Newcomer")
    child:addComponent("Script")
    child:setProperty("Script", "script", "Scripts/Lua/hello.lua")
end
return S)");
    stage.object("Maker", "make.lua");
    stage.start();
    stage.world->update(kStep);
    CHECK(stage.printed().empty());
    stage.world->update(kStep);
    CHECK(stage.printed() == rm::test::Lines{"hello Newcomer"});
    CHECK(stage.errors().empty());
}

TEST_CASE("rm.guest asks the host for a project in the Games folder and reports whether it runs",
          "[scripting][scene][guest]")
{
    rm::test::ScriptStage stage;
    const auto games = stage.project.path() / "Games";
    std::filesystem::create_directories(games / "Probe");
    std::ofstream(games / "Probe" / "Probe.rmproject") << "{}";
    std::ofstream(stage.project.path() / "Outside.rmproject") << "{}";
    stage.write("launcher.lua", R"(
local S = {}
function S:onStart()
    print(tostring(rm.guest.running()))
    print(select(2, pcall(rm.guest.start, "../Outside")))
    print(select(2, pcall(rm.guest.start, "")))
    print(tostring(rm.guest.start("Missing")))
    print(tostring(rm.guest.start("Probe")))
    self.frames = 0
end
function S:onUpdate()
    self.frames = self.frames + 1
    if self.frames == 2 then
        print(tostring(rm.guest.running()))
        rm.guest.stop()
    end
end
return S)");
    stage.object("Launcher", "launcher.lua");

    SECTION("A host world queues requests")
    {
        stage.start(rm::ScriptServices{.allowGuests = true});
        CHECK_FALSE(stage.world->takeGuestRequest().has_value());
        stage.world->update(kStep);
        const auto started = stage.world->takeGuestRequest();
        REQUIRE(started.has_value());
        CHECK(started->filename() == "Probe.rmproject");
        CHECK(std::filesystem::equivalent(*started, games / "Probe" / "Probe.rmproject"));
        stage.world->setGuestRunning(true);
        stage.world->update(kStep);
        const auto stopped = stage.world->takeGuestRequest();
        REQUIRE(stopped.has_value());
        CHECK(stopped->empty());
        const rm::test::Lines lines = stage.printed();
        REQUIRE(lines.size() == 6);
        CHECK(lines[0] == "false");
        CHECK_THAT(lines[1], ContainsSubstring("project folder name"));
        CHECK_THAT(lines[2], ContainsSubstring("project folder name"));
        CHECK(lines[3] == "false");
        CHECK(lines[4] == "true");
        CHECK(lines[5] == "true");
    }
    SECTION("A world without guests refuses them")
    {
        stage.start();
        stage.world->update(kStep);
        CHECK_FALSE(stage.world->takeGuestRequest().has_value());
        CHECK(stage.printed()[4] == "false");
    }
    CHECK(stage.errors().empty());
}

TEST_CASE("rm.guest and rm.host pass bounded messages of plain values", "[scripting][scene][guest]")
{
    rm::test::ScriptStage stage;
    stage.write("channel.lua", R"(
local S = {}
function S:onUpdate()
    self.frames = (self.frames or 0) + 1
    if self.frames == 1 then
        print(tostring(rm.guest.send("early", 1)))
        print(tostring(rm.host.send("up", 7, 0.5, "hi", true, nil)))
        print(select(2, pcall(rm.host.send, "bad", {})))
        print(select("#", rm.host.receive()))
    else
        local n, a, b, c, d, e = rm.host.receive()
        print(n, math.type(a), math.type(b), c, d, e)
        print(select("#", rm.host.receive()))
        local sent = 0
        for i = 1, 300 do
            if rm.host.send("flood", i) then sent = sent + 1 end
        end
        print(sent)
        print(tostring(rm.guest.send("now")))
    end
end
return S)");
    stage.object("Channel", "channel.lua");
    stage.start(rm::ScriptServices{.hosted = true});
    stage.world->update(kStep);

    auto messages = stage.world->takeMessages();
    REQUIRE(messages.size() == 1);
    CHECK(messages[0].name == "up");
    REQUIRE(messages[0].values.size() == 5);
    CHECK(std::get<int64_t>(messages[0].values[0]) == 7);
    CHECK(std::get<double>(messages[0].values[1]) == 0.5);
    CHECK(std::get<std::string>(messages[0].values[2]) == "hi");
    CHECK(std::get<bool>(messages[0].values[3]));
    CHECK(std::holds_alternative<std::monostate>(messages[0].values[4]));
    stage.world->deliver(std::move(messages));
    stage.world->setGuestRunning(true);
    stage.world->update(kStep);
    CHECK(stage.world->takeMessages().size() == rm::kMaxQueuedMessages);

    const rm::test::Lines lines = stage.printed();
    REQUIRE(lines.size() == 8);
    CHECK(lines[0] == "false");
    CHECK(lines[1] == "true");
    CHECK_THAT(lines[2], ContainsSubstring("only nil, booleans, numbers and strings"));
    CHECK(lines[3] == "0");
    CHECK(lines[4] == "up\tinteger\tfloat\thi\ttrue\tnil");
    CHECK(lines[5] == "0");
    CHECK(lines[6] == "256");
    CHECK(lines[7] == "false");
    CHECK(stage.errors().empty());
}

TEST_CASE("Delivered messages beyond the queue limit drop the oldest", "[scripting][scene][guest]")
{
    rm::test::ScriptStage stage;
    stage.write("reader.lua", R"(
local S = {}
function S:onUpdate()
    local count, first = 0, nil
    while true do
        local name, value = rm.guest.receive()
        if not name then break end
        first = first or value
        count = count + 1
    end
    print(count, first)
end
return S)");
    stage.object("Reader", "reader.lua");
    stage.start();
    std::vector<rm::ScriptMessage> messages;
    for (int64_t i = 1; i <= 300; ++i)
        messages.push_back({.name = "n", .values = {i}});
    stage.world->deliver(std::move(messages));
    stage.world->update(kStep);
    CHECK(stage.printed() == rm::test::Lines{"256\t45"});
}
#if defined(RM_ENABLE_ASSERTS)
TEST_CASE("A screen controller can gate template reads by revision", "[reload][scripting]")
{
    rm::test::ScriptStage stage;
    std::filesystem::create_directories(stage.project.path() / "Interfaces");
    std::ofstream(stage.project.path() / "Interfaces" / "toolbar.html") << "<div>Toolbar</div>";
    stage.write("controller.lua", R"(
return {onUpdate=function(self)
    local version = rm.screen.templateRevision and rm.screen.templateRevision() or 0
    if self.version ~= version then
        self.toolbar = rm.screen.template("toolbar.html")
        self.version = version
        print(self.toolbar)
    end
end})");
    stage.object("Screen", "controller.lua");
    stage.start();
    stage.world->update(0.016f);
    stage.world->update(0.016f);
    CHECK(stage.errors().empty());
    CHECK(stage.printed() == rm::test::Lines{"<div>Toolbar</div>"});
}
#endif

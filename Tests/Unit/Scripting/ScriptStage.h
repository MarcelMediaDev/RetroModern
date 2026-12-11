// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Scripting/ScriptStage.h
//  Description: Test setup shared by the scripting tests: a project folder with scripts, a scene and a script world.
//               What scripts `print` is read from the log.
// =====================================================================================================================

#pragma once

#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/ScriptComponents.h"
#include "Engine/Scripting/ScriptWorld.h"
#include "Tests/TestUtilities.h"

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace rm::test
{
// A project folder with scripts in it, a scene and a script world that runs them.
struct ScriptStage
{
    LogCapture log;
    TemporaryDirectory project;
    rm::ComponentRegistry registry;
    rm::Scene scene;
    std::unique_ptr<rm::ScriptWorld> world;

    ScriptStage()
    {
        rm::registerSceneTypes(registry);
        std::filesystem::create_directories(project.path() / "Scripts" / "Lua");
    }

    void write(const std::string& name, const std::string& source) const
    {
        std::ofstream file(project.path() / "Scripts" / "Lua" / name, std::ios::binary);
        file << source;
    }

    // An object that runs Scripts/Lua/<script>.
    rm::GameObject object(const std::string& name, const std::string& script, rm::ValueTable values = {})
    {
        rm::GameObject created = scene.createGameObject(name);
        created.addComponent<rm::ScriptComponent>(
            rm::ScriptComponent{.script = "Scripts/Lua/" + script, .values = std::move(values)});
        return created;
    }

    void start(rm::ScriptServices services = {})
    {
        world = std::make_unique<rm::ScriptWorld>(scene, registry, project.path(), services);
    }

    // What scripts printed, in order, and the errors.
    [[nodiscard]] std::vector<std::string> printed() const
    {
        std::vector<std::string> lines;
        for (const CapturedMessage& message : log.messages)
        {
            if (message.category == "Script" && message.level == rm::LogLevel::Info)
            {
                lines.push_back(message.text);
            }
        }
        return lines;
    }

    [[nodiscard]] std::string errors() const
    {
        std::string text;
        for (const CapturedMessage& message : log.messages)
        {
            if (message.level >= rm::LogLevel::Error)
            {
                text += message.text + "\n";
            }
        }
        return text;
    }
};

using Lines = std::vector<std::string>;

} // namespace rm::test
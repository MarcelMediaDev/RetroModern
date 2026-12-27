// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/InspectorTests.cpp
//  Description: Unit tests for the inspector rules (shared components, multi-object values, light properties) and
//               the environment command.
// =====================================================================================================================

#include "Editor/Commands/CommandHistory.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Inspector/InspectorRules.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace
{

rm::ComponentRegistry makeRegistry()
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    return registry;
}

std::vector<std::string> names(const std::vector<const rm::ComponentInfo*>& components)
{
    std::vector<std::string> result;
    for (const rm::ComponentInfo* component : components)
    {
        result.push_back(component->type.name);
    }
    return result;
}

} // namespace

TEST_CASE("The inspector shows the components every selected object has", "[editor][inspector]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    const rm::GameObject cube = rm::editor::createObject(scene, rm::editor::ObjectKind::Cube, {});
    const rm::GameObject lamp = rm::editor::createObject(scene, rm::editor::ObjectKind::PointLight, {});
    const rm::GameObject sphere = rm::editor::createObject(scene, rm::editor::ObjectKind::Sphere, {});

    const std::vector<std::string> both = names(rm::editor::sharedComponents(std::vector{cube, sphere}, registry));
    CHECK(std::ranges::find(both, "MeshRenderer") != both.end());
    CHECK(std::ranges::find(both, "Light") == both.end());

    const std::vector<std::string> mixed = names(rm::editor::sharedComponents(std::vector{cube, lamp}, registry));
    CHECK(std::ranges::find(mixed, "Transform") != mixed.end());
    CHECK(std::ranges::find(mixed, "MeshRenderer") == mixed.end());
    CHECK(std::ranges::find(mixed, "Light") == mixed.end());

    CHECK(rm::editor::sharedComponents({}, registry).empty());
}

TEST_CASE("Editing one axis of several vectors keeps the other axes of each", "[editor][inspector]")
{
    const glm::vec3 shown(1.0f, 2.0f, 3.0f);
    const glm::vec3 edited(5.0f, 2.0f, 3.0f);
    const glm::vec3 other(7.0f, 8.0f, 9.0f);
    CHECK(std::get<glm::vec3>(rm::editor::editedValue(shown, edited, other, rm::PropertyType::Vec3)) ==
          glm::vec3(5.0f, 8.0f, 9.0f));
    // Colours and other values are set as a whole.
    CHECK(std::get<glm::vec3>(rm::editor::editedValue(shown, edited, other, rm::PropertyType::Color)) == edited);
    CHECK(std::get<float>(rm::editor::editedValue(1.0f, 2.0f, 9.0f, rm::PropertyType::Float)) == 2.0f);
}

TEST_CASE("Light properties are shown for the light types they affect", "[editor][inspector]")
{
    using rm::LightType;
    using rm::editor::lightPropertyApplies;
    CHECK(lightPropertyApplies("intensity", LightType::Directional));
    CHECK_FALSE(lightPropertyApplies("range", LightType::Directional));
    CHECK(lightPropertyApplies("range", LightType::Point));
    CHECK_FALSE(lightPropertyApplies("outerConeAngle", LightType::Point));
    CHECK(lightPropertyApplies("outerConeAngle", LightType::Spot));
    CHECK(lightPropertyApplies("castsShadows", LightType::Spot));
    CHECK_FALSE(lightPropertyApplies("castsShadows", LightType::Point));
}

TEST_CASE("A game preset assignment can be undone back to inherit", "[editor][commands]")
{
    rm::Scene scene;
    rm::editor::CommandHistory history;
    auto after = scene.environment();
    after.renderPreset = "PS1 Widescreen";
    history.execute(std::make_unique<rm::editor::SetEnvironmentCommand>(scene, scene.environment(), after,
                                                                      "Change Game Preset"));
    CHECK(scene.environment().renderPreset == "PS1 Widescreen");
    history.undo();
    CHECK(scene.environment().renderPreset.empty());
    history.redo();
    CHECK(scene.environment().renderPreset == "PS1 Widescreen");
}

TEST_CASE("Environment changes undo, redo and merge within one edit", "[editor][commands]")
{
    rm::Scene scene;
    rm::editor::CommandHistory history;
    const rm::SceneEnvironment original = scene.environment();

    rm::SceneEnvironment foggy = original;
    foggy.fog = rm::FogSettings{};
    history.execute(std::make_unique<rm::editor::SetEnvironmentCommand>(scene, original, foggy, "Turn Fog On"));
    history.endEdit();
    REQUIRE(scene.environment().fog.has_value());

    for (const float start : {12.0f, 14.0f})
    {
        rm::SceneEnvironment after = scene.environment();
        after.fog->start = start;
        history.execute(
            std::make_unique<rm::editor::SetEnvironmentCommand>(scene, scene.environment(), after, "Change Fog"));
    }
    CHECK(scene.environment().fog->start == 14.0f);
    CHECK(history.undoName() == "Change Fog");

    history.undo();
    REQUIRE(scene.environment().fog.has_value());
    CHECK(scene.environment().fog->start == rm::FogSettings{}.start);
    history.undo();
    CHECK_FALSE(scene.environment().fog.has_value());
    history.redo();
    CHECK(scene.environment().fog.has_value());
}

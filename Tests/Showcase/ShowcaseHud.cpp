// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseHud.cpp
//  Description: The player and the interface of the Showcase project: the first-person player with footsteps, the
//               HUD (star counter, objective, exhibit information, star toast, victory panel), the buttons that take the
//               player to each pavilion and the music switch.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseKit.h"

#include <glm/geometric.hpp>

#include <array>
#include <string>

namespace rm::showcase
{

namespace
{

using namespace kit;

constexpr glm::vec3 kGold{1.0f, 0.72f, 0.1f};
constexpr glm::vec3 kPaper{1.0f, 0.97f, 0.85f};
constexpr glm::vec3 kDark{0.004f, 0.008f, 0.03f};

struct Place
{
    float anchorX = 0.5f;
    float anchorY = 0.5f;
    float pivotX = 0.5f;
    float pivotY = 0.5f;
    float x = 0.0f;
    float y = 0.0f;
    float width = 64.0f;
    float height = 12.0f;
};

void place(GameObject& object, const Place& at)
{
    auto& rect = object.getComponent<UiRectComponent>();
    rect.anchorX = at.anchorX;
    rect.anchorY = at.anchorY;
    rect.pivotX = at.pivotX;
    rect.pivotY = at.pivotY;
    rect.x = at.x;
    rect.y = at.y;
    rect.width = at.width;
    rect.height = at.height;
    rect.stretch = false;
}

GameObject panel(Scene& scene, const GameObject& parent, const std::string& name, const Place& at, float opacity = 0.6f,
                 const glm::vec3& color = kDark)
{
    GameObject object = editor::createUiObject(scene, editor::UiKind::Panel);
    object.setName(name);
    object.setParent(parent, false);
    place(object, at);
    object.getComponent<UiPanelComponent>() = UiPanelComponent{.color = color, .opacity = opacity};
    return object;
}

GameObject text(Scene& scene, const GameObject& parent, const std::string& name, const std::string& content,
                const Place& at, const glm::vec3& color = kPaper, UiTextAlign align = UiTextAlign::Center,
                float size = 8.0f)
{
    GameObject object = editor::createUiObject(scene, editor::UiKind::Text);
    object.setName(name);
    object.setParent(parent, false);
    place(object, at);
    auto& label = object.getComponent<UiTextComponent>();
    label.text = content;
    label.color = color;
    label.align = align;
    label.size = size;
    return object;
}

GameObject button(Scene& scene, const GameObject& parent, const std::string& name, const std::string& label,
                  const Place& at, const std::string& scriptFile, ValueTable values)
{
    GameObject object = editor::createUiObject(scene, editor::UiKind::Button);
    object.setName(name);
    object.setParent(parent, false);
    place(object, at);
    for (const GameObject& child : object.children())
    {
        GameObject labelObject = child;
        labelObject.setName(name + " Label");
        labelObject.getComponent<UiTextComponent>().text = label;
        labelObject.getComponent<UiTextComponent>().color = kPaper;
    }
    script(object, scriptFile, std::move(values));
    return object;
}

glm::vec3 entranceOf(const glm::vec3& centre)
{
    return centre - glm::normalize(centre) * 11.0f + glm::vec3(0.0f, 0.4f, 0.0f);
}

void buildHud(Scene& scene, const Assets& assets)
{
    GameObject canvas = editor::createUiObject(scene, editor::UiKind::Canvas);
    canvas.setName("HUD");
    script(canvas, "Hud.lua", {{"fanfare", assets.fanfare.toString()}});

    GameObject stars = panel(scene, canvas, "Stars Panel", {0.0f, 0.0f, 0.0f, 0.0f, 4.0f, 4.0f, 72.0f, 12.0f});
    text(scene, stars, "Stars Text", "STARS 0/7", {0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 72.0f, 8.0f}, kGold);

    const std::array<std::pair<const char*, const char*>, 7> menu{{{"Hub", "HUB"},
                                                                    {"Shapes", "SHAPES"},
                                                                    {"Light", "LIGHT"},
                                                                    {"Physics", "PHYSICS"},
                                                                    {"Audio", "AUDIO"},
                                                                    {"Lua", "LUA"},
                                                                    {"Visual", "VISUAL"}}};
    GameObject music = button(scene, canvas, "Music Button", "MUSIC ON", {1.0f, 0.0f, 1.0f, 0.0f, -4.0f, 4.0f, 64.0f, 12.0f},
                              "MusicToggle.lua", {});
    (void)music;

    GameObject objective = panel(scene, canvas, "Objective Panel", {0.5f, 0.0f, 0.5f, 0.0f, 0.0f, 19.0f, 312.0f, 12.0f});
    text(scene, objective, "Objective Text", "Explore the six pavilions. Find the 7 stars!",
         {0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 312.0f, 8.0f});

    GameObject info = panel(scene, canvas, "Info Panel", {0.5f, 0.0f, 0.5f, 0.0f, 0.0f, 34.0f, 312.0f, 42.0f}, 0.7f);
    text(scene, info, "Info Title", "TITLE", {0.5f, 0.0f, 0.5f, 0.0f, 0.0f, 4.0f, 304.0f, 8.0f}, kGold);
    text(scene, info, "Info Body", "Body", {0.5f, 0.0f, 0.5f, 0.0f, 0.0f, 16.0f, 304.0f, 26.0f});
    info.setActive(false);

    text(scene, canvas, "Crosshair", "+", {0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 8.0f, 8.0f}, kPaper);
    GameObject toast = text(scene, canvas, "Toast", "STAR FOUND!", {0.5f, 0.5f, 0.5f, 0.5f, 0.0f, -48.0f, 300.0f, 16.0f},
                            kGold, UiTextAlign::Center, 16.0f);
    toast.setActive(false);

    GameObject help = text(scene, canvas, "Help Text", "WASD MOVE  SHIFT RUN  SPACE JUMP  E USE  ESC MOUSE",
                           {0.5f, 1.0f, 0.5f, 1.0f, 0.0f, -20.0f, 316.0f, 8.0f}, glm::vec3(0.8f, 0.85f, 0.95f));
    (void)help;

    GameObject row = scene.createGameObject("Menu");
    row.setParent(canvas, false);
    row.addComponent<UiRectComponent>();
    place(row, {0.5f, 1.0f, 0.5f, 1.0f, 0.0f, -4.0f, 306.0f, 12.0f});
    float x = 0.0f;
    for (const auto& [target, label] : menu)
    {
        button(scene, row, std::string("Go ") + target, label, {0.0f, 0.5f, 0.0f, 0.5f, x, 0.0f, 42.0f, 12.0f},
               "Teleport.lua", {{"target", std::string("Teleport ") + target}});
        x += 44.0f;
    }

    GameObject victory = panel(scene, canvas, "Victory Panel", {0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 260.0f, 76.0f}, 0.85f);
    text(scene, victory, "Victory Title", "ALL 7 STARS FOUND!", {0.5f, 0.0f, 0.5f, 0.0f, 0.0f, 8.0f, 252.0f, 16.0f}, kGold,
         UiTextAlign::Center, 16.0f);
    text(scene, victory, "Victory Body",
         "You have seen the whole engine at work.\nKeep exploring, or build your own game\nwith RetroModern.",
         {0.5f, 0.0f, 0.5f, 0.0f, 0.0f, 32.0f, 252.0f, 30.0f});
    victory.setActive(false);
}

void buildTeleports(Scene& scene)
{
    GameObject markers = folder(scene, "Teleports");
    const std::array<std::pair<const char*, glm::vec3>, 7> targets{{{"Hub", {0.0f, 0.4f, 9.0f}},
                                                                     {"Shapes", entranceOf(kShapeGallery)},
                                                                     {"Light", entranceOf(kLightCourt)},
                                                                     {"Physics", entranceOf(kPhysicsYard)},
                                                                     {"Audio", entranceOf(kAudioGarden)},
                                                                     {"Lua", entranceOf(kScriptLab)},
                                                                     {"Visual", entranceOf(kVisualLab)}}};
    for (const auto& [name, position] : targets)
    {
        GameObject marker = scene.createGameObject(std::string("Teleport ") + name);
        marker.getTransform().position = position;
        marker.setParent(markers, false);
    }
}

} // namespace

void buildPlayerAndHud(Builder& builder)
{
    Scene& scene = builder.scene;
    GameObject player = editor::createPlayerObject(scene, {0.0f, 0.4f, 9.0f});
    player.getComponent<PlayerControllerComponent>().walkSpeed = 4.5f;
    player.getComponent<PlayerControllerComponent>().sprintSpeed = 8.0f;
    player.getComponent<PlayerControllerComponent>().jumpHeight = 1.1f;
    script(player, "Footsteps.lua", {{"sound", builder.assets.step.toString()}});

    buildTeleports(scene);
    buildHud(scene, builder.assets);

    GameObject wind = scene.createGameObject("Ambient Wind");
    sound(wind, builder.assets.wind, 0.35f, true, true, 1.0f, 0.0f, AudioBus::Effects);
}

} // namespace rm::showcase

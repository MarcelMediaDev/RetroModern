// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/UI/UiBuilderTests.cpp
//  Description: Unit tests for the game's interface: layout of canvases and elements, buttons and their clicks, the
//               interaction prompt, and the editor's Create > UI objects.
// =====================================================================================================================

#include "Editor/Scene/ObjectFactory.h"
#include "Engine/Assets/FontBaker.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Engine/UI/UiBuilder.h"
#include "Tests/TestFonts.h"
#include "Tests/TestUtilities.h"
#include "Tests/Unit/Scripting/ScriptStage.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/common.hpp>
#include <glm/gtc/epsilon.hpp>
#include <glm/vector_relational.hpp>

#include <memory>
#include <string>
#include <vector>

namespace
{

using rm::UiScaleMode;

constexpr uint32_t kWidth = 640;
constexpr uint32_t kHeight = 480; // twice the canvas's 240: a canvas pixel is two screen pixels

struct Stage
{
    rm::Scene scene;
    rm::ResourceRegistry resources;
    rm::UiBuilder builder;

    rm::GameObject canvas(int32_t sortOrder = 0, UiScaleMode mode = UiScaleMode::WholePixels)
    {
        rm::GameObject object = scene.createGameObject("Canvas");
        object.addComponent<rm::UiCanvasComponent>(rm::UiCanvasComponent{.scaleMode = mode, .sortOrder = sortOrder});
        return object;
    }

    rm::GameObject element(const std::string& name, const rm::GameObject& parent, rm::UiRectComponent rect = {})
    {
        rm::GameObject object = scene.createGameObject(name);
        object.setParent(parent, false);
        object.addComponent<rm::UiRectComponent>(rect);
        return object;
    }

    rm::GameObject panel(const std::string& name, const rm::GameObject& parent, rm::UiRectComponent rect = {})
    {
        rm::GameObject object = element(name, parent, rect);
        object.addComponent<rm::UiPanelComponent>();
        return object;
    }

    rm::GameObject button(const std::string& name, const rm::GameObject& parent, rm::UiRectComponent rect = {})
    {
        rm::GameObject object = element(name, parent, rect);
        object.addComponent<rm::UiButtonComponent>();
        return object;
    }

    rm::UiFrame build(std::optional<rm::UiMouse> mouse = std::nullopt, std::string_view prompt = {},
                      uint32_t width = kWidth, uint32_t height = kHeight)
    {
        return builder.build(scene, resources,
                             rm::UiFrameInput{.width = width, .height = height, .mouse = mouse, .prompt = prompt});
    }
};

glm::vec4 rectOf(const rm::UiFrame& frame, const rm::GameObject& object)
{
    const auto found = std::ranges::find(frame.rects, object.guid(), &rm::UiElementRect::object);
    INFO("object " << object.name());
    REQUIRE(found != frame.rects.end());
    return found->rect;
}
rm::UiMouse mouseAt(float x, float y, bool down = false)
{
    return rm::UiMouse{.position = {x, y}, .down = down};
}

} // namespace

TEST_CASE("An interface with no canvas draws nothing", "[ui]")
{
    Stage stage;
    stage.panel("Lonely", stage.scene.createGameObject("Root"));
    const rm::UiFrame frame = stage.build();
    CHECK(frame.quads.empty());
    CHECK(frame.rects.empty());
    CHECK_FALSE(frame.overButton);
}

TEST_CASE("A frame without size draws nothing", "[ui]")
{
    Stage stage;
    stage.panel("Box", stage.canvas());
    CHECK(stage.build(std::nullopt, {}, 0, 0).quads.empty());
}

TEST_CASE("A canvas fills the frame and an element sits at its anchor and pivot", "[ui][layout]")
{
    Stage stage;
    const rm::GameObject canvas = stage.canvas();
    const rm::GameObject centred = stage.panel("Centred", canvas, {.width = 100.0f, .height = 50.0f});
    const rm::GameObject corner = stage.panel("Corner", canvas,
                                              {.anchorX = 0.0f,
                                               .anchorY = 0.0f,
                                               .pivotX = 0.0f,
                                               .pivotY = 0.0f,
                                               .x = 10.0f,
                                               .y = 5.0f,
                                               .width = 20.0f,
                                               .height = 8.0f});
    const rm::GameObject bottomRight = stage.panel("Bottom right", canvas,
                                                   {.anchorX = 1.0f,
                                                    .anchorY = 1.0f,
                                                    .pivotX = 1.0f,
                                                    .pivotY = 1.0f,
                                                    .x = -4.0f,
                                                    .y = -4.0f,
                                                    .width = 10.0f,
                                                    .height = 10.0f});
    const rm::UiFrame frame = stage.build();

    CHECK(rectOf(frame, canvas) == glm::vec4(0.0f, 0.0f, 640.0f, 480.0f));
    CHECK(rectOf(frame, centred) == glm::vec4(220.0f, 190.0f, 200.0f, 100.0f));
    CHECK(rectOf(frame, corner) == glm::vec4(20.0f, 10.0f, 40.0f, 16.0f));
    CHECK(rectOf(frame, bottomRight) == glm::vec4(612.0f, 452.0f, 20.0f, 20.0f));
    REQUIRE(frame.quads.size() == 3);
    CHECK(frame.quads[0].position == glm::vec2(220.0f, 190.0f));
    CHECK(frame.quads[0].size == glm::vec2(200.0f, 100.0f));
}

TEST_CASE("A canvas scales by whole pixels or to fit the screen", "[ui][layout]")
{
    Stage whole;
    const rm::GameObject wholePanel = whole.panel("Box", whole.canvas(), {.width = 100.0f, .height = 50.0f});
    // 479 / 240 is 1.99: whole pixels round down, never below one.
    CHECK(rectOf(whole.build(std::nullopt, {}, 640, 479), wholePanel).z == 100.0f);
    CHECK(rectOf(whole.build(std::nullopt, {}, 640, 100), wholePanel).z == 100.0f);
    CHECK(rectOf(whole.build(std::nullopt, {}, 1920, 1080), wholePanel).z == 400.0f);

    Stage fit;
    const rm::GameObject fitPanel =
        fit.panel("Box", fit.canvas(0, UiScaleMode::FitScreen), {.width = 100.0f, .height = 50.0f});
    CHECK(rectOf(fit.build(std::nullopt, {}, 640, 360), fitPanel) == glm::vec4(245.0f, 143.0f, 150.0f, 75.0f));
}

TEST_CASE("A stretched element fills its parent and children are placed inside their parent", "[ui][layout]")
{
    Stage stage;
    const rm::GameObject canvas = stage.canvas();
    const rm::GameObject frameBox = stage.panel("Frame", canvas, {.width = 100.0f, .height = 60.0f});
    const rm::GameObject fill = stage.panel("Fill", frameBox, {.stretch = true});
    const rm::GameObject inset = stage.panel("Inset", frameBox,
                                             {.anchorX = 0.0f,
                                              .anchorY = 0.0f,
                                              .pivotX = 0.0f,
                                              .pivotY = 0.0f,
                                              .x = 5.0f,
                                              .y = 5.0f,
                                              .width = 10.0f,
                                              .height = 10.0f});
    const rm::UiFrame frame = stage.build();
    const glm::vec4 parent = rectOf(frame, frameBox);
    CHECK(rectOf(frame, fill) == parent);
    CHECK(rectOf(frame, inset) == glm::vec4(parent.x + 10.0f, parent.y + 10.0f, 20.0f, 20.0f));
}

TEST_CASE("Objects without a rect pass their parent's rectangle on", "[ui][layout]")
{
    Stage stage;
    const rm::GameObject canvas = stage.canvas();
    rm::GameObject folder = stage.scene.createGameObject("Folder");
    folder.setParent(canvas, false);
    const rm::GameObject box = stage.panel("Box", folder, {.width = 100.0f, .height = 50.0f});
    CHECK(rectOf(stage.build(), box) == glm::vec4(220.0f, 190.0f, 200.0f, 100.0f));
}

TEST_CASE("Inactive objects and what is below them are not drawn", "[ui][layout]")
{
    Stage stage;
    const rm::GameObject canvas = stage.canvas();
    rm::GameObject hidden = stage.panel("Hidden", canvas);
    const rm::GameObject child = stage.panel("Child", hidden);
    stage.panel("Visible", canvas);
    hidden.setActive(false);
    const rm::UiFrame frame = stage.build();
    CHECK(frame.quads.size() == 1);
    CHECK(std::ranges::none_of(frame.rects,
                               [&](const rm::UiElementRect& placed) { return placed.object == child.guid(); }));

    rm::GameObject off = stage.canvas();
    stage.panel("On a hidden canvas", off);
    off.setActive(false);
    CHECK(stage.build().quads.size() == 1);
}

TEST_CASE("Canvases with a higher sort order are drawn over lower ones and parents before children", "[ui][layout]")
{
    Stage stage;
    const rm::GameObject front = stage.canvas(5);
    const rm::GameObject back = stage.canvas(-1);
    rm::GameObject frontPanel = stage.panel("Front", front, {.width = 10.0f, .height = 10.0f});
    rm::GameObject backPanel = stage.panel("Back", back, {.width = 20.0f, .height = 20.0f});
    frontPanel.getComponent<rm::UiPanelComponent>().color = {1.0f, 0.0f, 0.0f};
    const rm::GameObject nested = stage.panel("Nested", backPanel, {.width = 4.0f, .height = 4.0f});
    const rm::UiFrame frame = stage.build();
    REQUIRE(frame.quads.size() == 3);
    CHECK(frame.quads[0].size == glm::vec2(40.0f)); // back
    CHECK(frame.quads[1].size == glm::vec2(8.0f));  // nested, over its parent
    CHECK(frame.quads[2].size == glm::vec2(20.0f)); // front canvas, over all of the other
    CHECK(nested.isValid());
}

TEST_CASE("Colours are linear in the components and encoded for the screen", "[ui][draw]")
{
    Stage stage;
    rm::GameObject box = stage.panel("Box", stage.canvas());
    box.getComponent<rm::UiPanelComponent>() = rm::UiPanelComponent{.color = {0.0f, 0.5f, 1.0f}, .opacity = 0.25f};
    const rm::UiFrame frame = stage.build();
    REQUIRE(frame.quads.size() == 1);
    CHECK(frame.quads[0].color.r == Catch::Approx(0.0f));
    CHECK(frame.quads[0].color.g == Catch::Approx(0.7354).margin(0.001));
    CHECK(frame.quads[0].color.b == Catch::Approx(1.0f));
    CHECK(frame.quads[0].color.a == Catch::Approx(0.25f));
}

TEST_CASE("An image uses its texture, and is skipped while the texture is missing", "[ui][draw]")
{
    Stage stage;
    rm::GameObject image = stage.element("Picture", stage.canvas());
    const rm::Guid texture = rm::Guid::generate();
    image.addComponent<rm::UiImageComponent>(rm::UiImageComponent{.texture = texture, .smooth = true});
    CHECK(stage.build().quads.empty());

    REQUIRE(stage.resources.addTexture(texture, rm::TextureHandle{.index = 7}).has_value());
    const rm::UiFrame frame = stage.build();
    REQUIRE(frame.quads.size() == 1);
    CHECK(frame.quads[0].texture == rm::TextureHandle{.index = 7});
    CHECK(frame.quads[0].smooth);
    CHECK(glm::all(glm::epsilonEqual(frame.quads[0].color, glm::vec4(1.0f), 1e-5f)));
}

TEST_CASE("Text is drawn in its element with a shadow behind it", "[ui][draw]")
{
    Stage stage;
    rm::GameObject text = stage.element("Label", stage.canvas(), {.width = 200.0f, .height = 20.0f});
    text.addComponent<rm::UiTextComponent>(rm::UiTextComponent{.text = "Hi"});
    rm::UiFrame frame = stage.build();
    REQUIRE(frame.quads.size() == 4);                      // two letters, twice
    CHECK(frame.quads[0].color.a == Catch::Approx(0.75f)); // the shadow comes first
    CHECK(frame.quads[0].color.r == 0.0f);
    CHECK(glm::all(glm::epsilonEqual(frame.quads[2].color, glm::vec4(1.0f), 1e-5f)));
    CHECK(frame.quads[0].position == frame.quads[2].position + glm::vec2(2.0f)); // a canvas pixel of two

    text.getComponent<rm::UiTextComponent>().shadow = false;
    CHECK(stage.build().quads.size() == 2);
    text.getComponent<rm::UiTextComponent>().text.clear();
    CHECK(stage.build().quads.empty());
}

TEST_CASE("Text is larger in whole multiples of the font", "[ui][draw]")
{
    Stage stage;
    rm::GameObject text = stage.element("Label", stage.canvas(), {.width = 200.0f, .height = 40.0f});
    text.addComponent<rm::UiTextComponent>(rm::UiTextComponent{.text = "A", .size = 16.0f, .shadow = false});
    const rm::UiFrame frame = stage.build();
    REQUIRE(frame.quads.size() == 1);
    CHECK(frame.quads[0].size == glm::vec2(20.0f, 32.0f)); // 5 x 8 font pixels, four screen pixels each
}

TEST_CASE("A button shows its state and reports a click when released over it", "[ui][button]")
{
    Stage stage;
    const rm::GameObject button = stage.button("Play", stage.canvas(), {.width = 100.0f, .height = 50.0f});
    const rm::UiButtonComponent colours = button.getComponent<rm::UiButtonComponent>();
    const auto colourOf = [&](const rm::UiFrame& frame) { return frame.quads.at(0).color; };

    const rm::UiFrame idle = stage.build(mouseAt(5.0f, 5.0f));
    CHECK_FALSE(idle.overButton);
    const rm::UiFrame hover = stage.build(mouseAt(320.0f, 240.0f));
    CHECK(hover.overButton);
    CHECK(colourOf(hover) != colourOf(idle));
    CHECK(hover.clicks.empty());

    const rm::UiFrame pressed = stage.build(mouseAt(320.0f, 240.0f, true));
    CHECK(colourOf(pressed) != colourOf(hover));
    CHECK(colourOf(pressed) != colourOf(idle));
    CHECK(pressed.clicks.empty());

    const rm::UiFrame released = stage.build(mouseAt(320.0f, 240.0f));
    CHECK(released.clicks == std::vector{button.guid()});
    CHECK(stage.build(mouseAt(320.0f, 240.0f)).clicks.empty()); // once
    CHECK(colours.interactable);
}

TEST_CASE("A button is only clicked by a press and a release on it", "[ui][button]")
{
    Stage stage;
    const rm::GameObject button = stage.button("Play", stage.canvas(), {.width = 100.0f, .height = 50.0f});

    SECTION("pressed on it, released outside")
    {
        stage.build(mouseAt(320.0f, 240.0f, true));
        CHECK(stage.build(mouseAt(5.0f, 5.0f)).clicks.empty());
        CHECK(stage.build(mouseAt(320.0f, 240.0f)).clicks.empty());
    }
    SECTION("pressed outside, moved onto it and released")
    {
        stage.build(mouseAt(5.0f, 5.0f, true));
        stage.build(mouseAt(320.0f, 240.0f, true));
        CHECK(stage.build(mouseAt(320.0f, 240.0f)).clicks.empty());
    }
    SECTION("the mouse leaves the frame while it is held")
    {
        stage.build(mouseAt(320.0f, 240.0f, true));
        CHECK(stage.build(std::nullopt).clicks.empty());
        CHECK(stage.build(mouseAt(320.0f, 240.0f)).clicks.empty());
    }
    SECTION("held while the mouse enters")
    {
        CHECK(stage.build(mouseAt(320.0f, 240.0f, true)).clicks.empty());
        CHECK(stage.build(mouseAt(320.0f, 240.0f)).clicks == std::vector{button.guid()});
    }
}

TEST_CASE("A button that cannot be clicked ignores the mouse and is drawn faded", "[ui][button]")
{
    Stage stage;
    rm::GameObject button = stage.button("Play", stage.canvas(), {.width = 100.0f, .height = 50.0f});
    const float opacity = stage.build().quads.at(0).color.a;
    button.getComponent<rm::UiButtonComponent>().interactable = false;
    const rm::UiFrame faded = stage.build(mouseAt(320.0f, 240.0f, true));
    CHECK(faded.quads.at(0).color.a < opacity);
    CHECK_FALSE(faded.overButton);
    CHECK(stage.build(mouseAt(320.0f, 240.0f)).clicks.empty());
}

TEST_CASE("The topmost button under the mouse gets the click", "[ui][button]")
{
    Stage stage;
    const rm::GameObject canvas = stage.canvas();
    const rm::GameObject under = stage.button("Under", canvas, {.width = 100.0f, .height = 50.0f});
    const rm::GameObject over = stage.button("Over", canvas, {.width = 40.0f, .height = 20.0f});
    stage.build(mouseAt(320.0f, 240.0f, true));
    CHECK(stage.build(mouseAt(320.0f, 240.0f)).clicks == std::vector{over.guid()});
    stage.build(mouseAt(250.0f, 200.0f, true));
    CHECK(stage.build(mouseAt(250.0f, 200.0f)).clicks == std::vector{under.guid()});
}

TEST_CASE("The interaction prompt is drawn as text unless a canvas turns it off", "[ui][prompt]")
{
    Stage stage;
    CHECK(stage.build(std::nullopt, "").quads.empty());

    // Without a canvas it still shows, at the default size: a box and "[E] Open" with shadows.
    const rm::UiFrame shown = stage.build(std::nullopt, "Open");
    REQUIRE(shown.quads.size() == 1 + 2 * 7); // "[E] Open" has seven visible characters
    CHECK(shown.quads[0].color.a == Catch::Approx(0.6f));
    CHECK(shown.quads[0].position.y == Catch::Approx(0.8f * kHeight - 6.0f).margin(1.0f));

    rm::GameObject canvas = stage.canvas();
    CHECK(stage.build(std::nullopt, "Open").quads.size() == shown.quads.size());
    canvas.getComponent<rm::UiCanvasComponent>().interactionPrompt = false;
    CHECK(stage.build(std::nullopt, "Open").quads.empty());
}

TEST_CASE("Create > UI makes a canvas and elements with their components", "[ui][editor]")
{
    rm::Scene scene;
    for (const rm::editor::UiKindInfo& info : rm::editor::uiKinds())
    {
        const rm::GameObject object = rm::editor::createUiObject(scene, info.kind);
        CHECK(object.name() == info.label);
        CHECK_FALSE(object.parent().isValid());
        CHECK(std::string(info.tooltip).size() > 10);
        CHECK(object.hasComponent<rm::UiCanvasComponent>() == (info.kind == rm::editor::UiKind::Canvas));
        CHECK(object.hasComponent<rm::UiRectComponent>() == (info.kind != rm::editor::UiKind::Canvas));
    }
    // A button has a label below it.
    const rm::GameObject button = rm::editor::createUiObject(scene, rm::editor::UiKind::Button);
    REQUIRE(button.children().size() == 1);
    const rm::GameObject label = button.children().front();
    CHECK(label.getComponent<rm::UiRectComponent>().stretch);
    CHECK(label.getComponent<rm::UiTextComponent>().text == "Button");
}

TEST_CASE("An interface survives saving and loading", "[ui][serialization]")
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    rm::Scene source;
    rm::GameObject canvas = rm::editor::createUiObject(source, rm::editor::UiKind::Canvas);
    canvas.getComponent<rm::UiCanvasComponent>() = rm::UiCanvasComponent{
        .scaleMode = UiScaleMode::FitScreen, .referenceHeight = 180, .sortOrder = 3, .interactionPrompt = false};
    rm::GameObject button = rm::editor::createUiObject(source, rm::editor::UiKind::Button);
    button.setParent(canvas, false);
    button.getComponent<rm::UiRectComponent>() = rm::UiRectComponent{.anchorX = 1.0f, .x = -8.0f, .width = 50.0f};
    button.getComponent<rm::UiButtonComponent>().interactable = false;
    button.children().front().getComponent<rm::UiTextComponent>() = rm::UiTextComponent{.text = "Quit\nnow",
                                                                                        .size = 16.0f,
                                                                                        .color = {1.0f, 0.5f, 0.0f},
                                                                                        .align = rm::UiTextAlign::Right,
                                                                                        .shadow = false};

    const rm::Guid root = canvas.guid();
    const std::string text = rm::serializeObjects(source, std::vector{root}, registry);
    rm::Scene loaded;
    REQUIRE(rm::deserializeObjects(text, "ui", registry, loaded).has_value());

    const rm::GameObject loadedCanvas = loaded.findByGuid(root);
    REQUIRE(loadedCanvas.isValid());
    const auto& canvasData = loadedCanvas.getComponent<rm::UiCanvasComponent>();
    CHECK(canvasData.scaleMode == UiScaleMode::FitScreen);
    CHECK(canvasData.referenceHeight == 180);
    CHECK(canvasData.sortOrder == 3);
    CHECK_FALSE(canvasData.interactionPrompt);

    const rm::GameObject loadedButton = loaded.findByGuid(button.guid());
    REQUIRE(loadedButton.isValid());
    CHECK(loadedButton.parent().guid() == root);
    CHECK(loadedButton.getComponent<rm::UiRectComponent>().anchorX == 1.0f);
    CHECK(loadedButton.getComponent<rm::UiRectComponent>().x == -8.0f);
    CHECK(loadedButton.getComponent<rm::UiRectComponent>().width == 50.0f);
    CHECK_FALSE(loadedButton.getComponent<rm::UiButtonComponent>().interactable);
    const auto& label = loadedButton.children().front().getComponent<rm::UiTextComponent>();
    CHECK(label.text == "Quit\nnow");
    CHECK(label.size == 16.0f);
    CHECK(label.color == glm::vec3(1.0f, 0.5f, 0.0f));
    CHECK(label.align == rm::UiTextAlign::Right);
    CHECK_FALSE(label.shadow);
}

TEST_CASE("Text with a project font is drawn at the size it shows on the screen", "[ui][font]")
{
    Stage stage;
    const auto file = std::make_shared<const std::vector<uint8_t>>(rm::test::makeSquareFont());
    const rm::Guid font = rm::Guid::generate();
    stage.resources.setFont(font, rm::FontResource{.data = file});
    rm::GameObject text = stage.element("Label", stage.canvas(), {.width = 200.0f, .height = 40.0f});
    text.addComponent<rm::UiTextComponent>(
        rm::UiTextComponent{.text = "A", .font = font, .size = 10.0f, .shadow = false});

    // Ten canvas pixels is twenty on the screen, where the font's 'A' is 10 wide and 14 tall.
    rm::UiFrame frame = stage.build();
    REQUIRE(frame.quads.size() == 1);
    CHECK(frame.quads[0].size.x == Catch::Approx(10.0f).margin(1.5));
    CHECK(frame.quads[0].size.y == Catch::Approx(14.0f).margin(1.5));
    CHECK_FALSE(frame.quads[0].smooth);

    // Twice the size: twice the screen pixels, drawn again rather than stretched.
    text.getComponent<rm::UiTextComponent>().size = 20.0f;
    frame = stage.build();
    REQUIRE(frame.quads.size() == 1);
    CHECK(frame.quads[0].size.y == Catch::Approx(28.0f).margin(1.5));

    // A shadow is a canvas pixel (two on the screen) down and to the right.
    text.getComponent<rm::UiTextComponent>().shadow = true;
    frame = stage.build();
    REQUIRE(frame.quads.size() == 2);
    CHECK(frame.quads[0].position == frame.quads[1].position + glm::vec2(2.0f));

    // A font that is imported again is drawn again.
    stage.resources.setFont(font, rm::FontResource{.data = std::make_shared<const std::vector<uint8_t>>(*file)});
    CHECK(stage.build().quads.size() == 2);
}

TEST_CASE("Text whose font is not in the project falls back to the built-in font", "[ui][font]")
{
    const rm::test::LogCapture capture;
    Stage stage;
    rm::GameObject text = stage.element("Label", stage.canvas(), {.width = 200.0f, .height = 40.0f});
    text.addComponent<rm::UiTextComponent>(
        rm::UiTextComponent{.text = "A", .font = rm::Guid::generate(), .shadow = false});
    for (int frame = 0; frame < 3; ++frame)
    {
        const rm::UiFrame built = stage.build();
        REQUIRE(built.quads.size() == 1);
        CHECK(built.quads[0].size == glm::vec2(10.0f, 16.0f)); // 5 x 8 font pixels at two screen pixels each
    }
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1); // said once
}

TEST_CASE("A font that cannot be drawn falls back to the built-in font", "[ui][font]")
{
    const rm::test::LogCapture capture;
    Stage stage;
    const rm::Guid font = rm::Guid::generate();
    stage.resources.setFont(font, rm::FontResource{.data = std::make_shared<const std::vector<uint8_t>>(4, 0)});
    rm::GameObject text = stage.element("Label", stage.canvas(), {.width = 200.0f, .height = 40.0f});
    text.addComponent<rm::UiTextComponent>(rm::UiTextComponent{.text = "A", .font = font, .shadow = false});
    for (int frame = 0; frame < 3; ++frame)
    {
        const rm::UiFrame built = stage.build();
        REQUIRE(built.quads.size() == 1);
        CHECK(built.quads[0].size == glm::vec2(10.0f, 16.0f));
    }
    CHECK(capture.countAtLeast(rm::LogLevel::Error) == 1); // said once
}
TEST_CASE("A click is passed to the onClick function of the button's script", "[ui][scripting]")
{
    rm::test::ScriptStage stage;
    stage.write("Menu.lua", R"(
local S = {}
function S:onClick() print("clicked " .. self.gameObject.name) end
return S
)");
    rm::GameObject button = stage.object("Start", "Menu.lua");
    rm::GameObject other = stage.object("Other", "Menu.lua");
    stage.start();
    stage.world->update(1.0f / 60.0f);
    stage.world->click(button.guid());
    CHECK(stage.errors().empty());
    CHECK(stage.printed() == rm::test::Lines{"clicked Start"});
    CHECK(other.isValid());
}
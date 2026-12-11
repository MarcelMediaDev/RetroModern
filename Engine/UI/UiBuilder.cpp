// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/UI/UiBuilder.cpp
//  Description: Implementation of the interface layout and drawing.
// =====================================================================================================================

#include "Engine/UI/UiBuilder.h"

#include "Engine/Assets/FontBaker.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/UI/UiFont.h"
#include "Engine/UI/UiText.h"

#include <glm/common.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <cmath>
#include <string>

namespace rm
{

namespace
{

constexpr float kPromptHeight = 0.8f;    // of the frame, from the top, where the prompt's box starts
constexpr float kPromptPadding = 3.0f;   // canvas pixels around the prompt's text
constexpr float kDisabledOpacity = 0.4f; // of a button that cannot be clicked
constexpr float kShadowOpacity = 0.75f;
constexpr int32_t kDefaultReferenceHeight = 240;
constexpr float kMinFontPixels = 4.0f; // the range of sizes a font is drawn at
constexpr float kMaxFontPixels = 128.0f;

// What the interface draws is shown as it is, so colours go from the linear values of the components to the encoding
// of the screen.
float encode(float linear)
{
    linear = std::max(linear, 0.0f);
    return linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
}

glm::vec4 displayColor(const glm::vec3& linear, float opacity)
{
    return {encode(linear.r), encode(linear.g), encode(linear.b), std::clamp(opacity, 0.0f, 1.0f)};
}

// How many screen pixels a canvas pixel is.
float canvasScale(const UiCanvasComponent& canvas, uint32_t frameHeight)
{
    const float reference = static_cast<float>(std::max(canvas.referenceHeight, 1));
    const float ratio = static_cast<float>(frameHeight) / reference;
    return canvas.scaleMode == UiScaleMode::WholePixels ? std::max(std::floor(ratio), 1.0f) : ratio;
}

glm::vec4 rectOf(const UiRectComponent& rect, const glm::vec4& parent, float scale)
{
    if (rect.stretch)
    {
        return parent;
    }
    const glm::vec2 size(std::round(std::max(rect.width, 0.0f) * scale),
                         std::round(std::max(rect.height, 0.0f) * scale));
    const glm::vec2 anchor(parent.x + rect.anchorX * parent.z, parent.y + rect.anchorY * parent.w);
    const glm::vec2 corner(std::round(anchor.x + rect.x * scale - rect.pivotX * size.x),
                           std::round(anchor.y + rect.y * scale - rect.pivotY * size.y));
    return {corner, size};
}

bool contains(const glm::vec4& rect, const glm::vec2& point)
{
    return point.x >= rect.x && point.y >= rect.y && point.x < rect.x + rect.z && point.y < rect.y + rect.w;
}

// An element in the order it is drawn.
struct Placed
{
    GameObject object;
    glm::vec4 rect{0.0f};
    float scale = 1.0f; // of its canvas
};

bool hasVisual(const GameObject& object)
{
    return object.hasComponent<UiPanelComponent>() || object.hasComponent<UiImageComponent>() ||
           object.hasComponent<UiTextComponent>() || object.hasComponent<UiButtonComponent>();
}

TextStyle pixelTextStyle(TextureHandle atlas, float canvasScaleValue, float size)
{
    // Whole multiples of the font's pixels, so every pixel of a letter is the same size.
    const float multiple = std::max(std::round(size / kPixelFontCell), 1.0f);
    return TextStyle{.face = &pixelFont(), .atlas = atlas, .scale = multiple * canvasScaleValue};
}

// shadowOffset is how far the dark copy behind the text lies down and to the right, in screen pixels; zero for none.
void addShadowedText(std::string_view text, const TextStyle& style, UiTextAlign align, const glm::vec4& box,
                     const glm::vec3& color, float opacity, float shadowOffset, std::vector<UiQuad>& out)
{
    const glm::vec2 position(box.x, box.y);
    const glm::vec2 size(box.z, box.w);
    if (shadowOffset > 0.0f)
    {
        layoutText(text, style, align, position + glm::vec2(shadowOffset), size,
                   glm::vec4(0.0f, 0.0f, 0.0f, std::clamp(opacity, 0.0f, 1.0f) * kShadowOpacity), out);
    }
    layoutText(text, style, align, position, size, displayColor(color, opacity), out);
}

} // namespace

void UiBuilder::uploadPixelFont(Renderer* renderer)
{
    if (renderer == nullptr || m_pixelAtlas.isValid())
    {
        return;
    }
    if (const Result<TextureHandle> atlas = renderer->createTexture(pixelFont().atlas); atlas)
    {
        m_pixelAtlas = *atlas;
    }
    else
    {
        RM_LOG_ERROR("UI", "The built-in font could not be uploaded: {}", atlas.error().message);
    }
}

const UiBuilder::BakedFont* UiBuilder::bakedFont(const Guid& id, const FontResource& font, uint32_t pixelHeight,
                                                 Renderer* renderer)
{
    const auto found = std::ranges::find_if(m_baked, [&](const std::unique_ptr<BakedFont>& entry)
                                            { return entry->font == id && entry->pixelHeight == pixelHeight; });
    BakedFont* entry = found != m_baked.end() ? found->get() : nullptr;
    if (entry != nullptr && entry->source != font.data.get())
    {
        // The font was imported again: its characters are drawn again. The old atlas stays on the graphics card.
        m_baked.erase(found);
        entry = nullptr;
    }
    if (entry == nullptr)
    {
        auto created = std::make_unique<BakedFont>();
        created->font = id;
        created->pixelHeight = pixelHeight;
        created->source = font.data.get();
        if (Result<FontFace> face = bakeFont(*font.data, static_cast<float>(pixelHeight)); face)
        {
            created->face = std::move(*face);
        }
        else
        {
            RM_LOG_ERROR("UI", "A font could not be drawn at {} pixels, so the built-in font is used instead: {}",
                         pixelHeight, face.error().message);
            created->failed = true;
        }
        entry = m_baked.emplace_back(std::move(created)).get();
    }
    if (entry->failed)
    {
        return nullptr;
    }
    if (!entry->atlas.isValid() && renderer != nullptr)
    {
        if (const Result<TextureHandle> atlas = renderer->createTexture(entry->face.atlas); atlas)
        {
            entry->atlas = *atlas;
        }
        else
        {
            RM_LOG_ERROR("UI", "The atlas of a font could not be uploaded: {}", atlas.error().message);
            entry->failed = true;
            return nullptr;
        }
    }
    return entry;
}

UiBuilder::TextChoice UiBuilder::chooseText(const GameObject& object, const UiTextComponent& text, float scale,
                                            const ResourceRegistry& resources, Renderer* renderer)
{
    if (text.font.isValid())
    {
        if (const FontResource* font = resources.findFont(text.font); font != nullptr && font->data != nullptr)
        {
            // Drawn at exactly the size it appears on the screen, so its pixels stay sharp.
            const float pixelHeight = std::clamp(std::round(text.size * scale), kMinFontPixels, kMaxFontPixels);
            if (const BakedFont* baked = bakedFont(text.font, *font, static_cast<uint32_t>(pixelHeight), renderer);
                baked != nullptr)
            {
                return {TextStyle{.face = &baked->face, .atlas = baked->atlas, .scale = 1.0f},
                        text.shadow ? std::max(std::round(scale), 1.0f) : 0.0f};
            }
        }
        else if (m_reported.insert(object.guid()).second)
        {
            RM_LOG_WARN("UI", "'{}' uses a font that is not in the project, so it is drawn with the built-in font",
                        object.name());
        }
    }
    const TextStyle style = pixelTextStyle(m_pixelAtlas, scale, text.size);
    return {style, text.shadow ? std::max(std::round(style.scale), 1.0f) : 0.0f};
}

UiFrame UiBuilder::build(Scene& scene, const ResourceRegistry& resources, const UiFrameInput& input)
{
    uploadPixelFont(input.renderer);
    UiFrame frame;
    if (input.width == 0 || input.height == 0)
    {
        m_pressed = {};
        m_wasDown = false;
        return frame;
    }
    const glm::vec4 screen(0.0f, 0.0f, static_cast<float>(input.width), static_cast<float>(input.height));

    struct Canvas
    {
        GameObject object;
        const UiCanvasComponent* component;
    };
    std::vector<Canvas> canvases;
    for (const entt::entity entity : scene.registry().view<UiCanvasComponent>())
    {
        const GameObject object(&scene, entity);
        if (object.isActiveInHierarchy())
        {
            canvases.push_back({object, &object.getComponent<UiCanvasComponent>()});
        }
    }
    std::ranges::stable_sort(canvases, {}, [](const Canvas& canvas) { return canvas.component->sortOrder; });

    // Places the elements below `parent`, depth first: a parent is drawn before its children, a child over its
    // siblings before it. An object without a UI Rect shares its parent's rectangle with its children.
    std::vector<Placed> placed;
    const auto place = [&](auto&& self, const GameObject& parent, const glm::vec4& parentRect, float scale) -> void
    {
        for (const GameObject& child : parent.children())
        {
            if (!child.isActive() || child.hasComponent<UiCanvasComponent>())
            {
                continue;
            }
            glm::vec4 rect = parentRect;
            if (const auto* rectComponent = child.tryGetComponent<UiRectComponent>(); rectComponent != nullptr)
            {
                rect = rectOf(*rectComponent, parentRect, scale);
                placed.push_back({child, rect, scale});
            }
            else if (hasVisual(child) && m_reported.insert(child.guid()).second)
            {
                RM_LOG_WARN("UI", "'{}' has an interface component but no UI Rect, so it is not drawn", child.name());
            }
            self(self, child, rect, scale);
        }
    };
    for (const Canvas& canvas : canvases)
    {
        const float scale = canvasScale(*canvas.component, input.height);
        frame.rects.push_back({canvas.object.guid(), screen});
        place(place, canvas.object, screen, scale);
    }
    for (const Placed& element : placed)
    {
        frame.rects.push_back({element.object.guid(), element.rect});
    }

    // The topmost button under the mouse that can be clicked.
    Guid hovered;
    if (input.mouse)
    {
        for (auto element = placed.rbegin(); element != placed.rend(); ++element)
        {
            const auto* button = element->object.tryGetComponent<UiButtonComponent>();
            if (button != nullptr && button->interactable && contains(element->rect, input.mouse->position))
            {
                hovered = element->object.guid();
                break;
            }
        }
    }
    frame.overButton = hovered.isValid();
    const bool down = input.mouse && input.mouse->down;
    if (down && !m_wasDown && hovered.isValid())
    {
        m_pressed = hovered;
    }
    if (!down && m_pressed.isValid())
    {
        if (input.mouse && m_pressed == hovered)
        {
            frame.clicks.push_back(m_pressed);
        }
        m_pressed = {};
    }
    m_wasDown = down;

    for (const Placed& element : placed)
    {
        const GameObject& object = element.object;
        const glm::vec2 position(element.rect.x, element.rect.y);
        const glm::vec2 size(element.rect.z, element.rect.w);
        if (const auto* panel = object.tryGetComponent<UiPanelComponent>(); panel != nullptr)
        {
            frame.quads.push_back(
                UiQuad{.position = position, .size = size, .color = displayColor(panel->color, panel->opacity)});
        }
        if (const auto* button = object.tryGetComponent<UiButtonComponent>(); button != nullptr)
        {
            const bool pressed = m_pressed == object.guid() && hovered == object.guid() && down;
            const glm::vec3& color =
                pressed ? button->pressedColor : (hovered == object.guid() ? button->hoverColor : button->color);
            frame.quads.push_back(UiQuad{
                .position = position,
                .size = size,
                .color =
                    displayColor(color, button->interactable ? button->opacity : button->opacity * kDisabledOpacity)});
        }
        if (const auto* image = object.tryGetComponent<UiImageComponent>();
            image != nullptr && image->texture.isValid())
        {
            const TextureHandle texture = resources.findTexture(image->texture);
            if (texture.isValid())
            {
                frame.quads.push_back(UiQuad{.position = position,
                                             .size = size,
                                             .color = displayColor(image->tint, image->opacity),
                                             .texture = texture,
                                             .smooth = image->smooth});
            }
            else if (m_reported.insert(object.guid()).second)
            {
                RM_LOG_WARN("UI", "'{}' shows a texture that is not in the project", object.name());
            }
        }
        if (const auto* text = object.tryGetComponent<UiTextComponent>(); text != nullptr && !text->text.empty())
        {
            const TextChoice choice = chooseText(object, *text, element.scale, resources, input.renderer);
            addShadowedText(text->text, choice.style, text->align, element.rect, text->color, text->opacity,
                            choice.shadowOffset, frame.quads);
        }
    }

    const bool promptOff =
        std::ranges::any_of(canvases, [](const Canvas& canvas) { return !canvas.component->interactionPrompt; });
    if (!input.prompt.empty() && !promptOff)
    {
        const UiCanvasComponent fallback{.referenceHeight = kDefaultReferenceHeight};
        const float scale = canvasScale(canvases.empty() ? fallback : *canvases.front().component, input.height);
        const TextStyle style = pixelTextStyle(m_pixelAtlas, scale, kPixelFontCell);
        const std::string line = "[E] " + std::string(input.prompt);
        const glm::vec2 text = measureText(line, style);
        const float pad = std::round(kPromptPadding * scale);
        const glm::vec4 box(std::round((screen.z - text.x) * 0.5f - pad), std::round(screen.w * kPromptHeight - pad),
                            text.x + pad * 2.0f, text.y + pad * 2.0f);
        frame.quads.push_back(
            UiQuad{.position = {box.x, box.y}, .size = {box.z, box.w}, .color = {0.0f, 0.0f, 0.0f, 0.6f}});
        addShadowedText(line, style, UiTextAlign::Center, box, glm::vec3(1.0f), 1.0f, std::max(std::round(scale), 1.0f),
                        frame.quads);
    }
    return frame;
}

} // namespace rm
// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/UI/WorldScreens.h
//  Description: Interactive local documents for mesh surfaces in a running scene.
// =====================================================================================================================

#pragma once
#include "Engine/Core/Guid.h"
#include "Engine/Renderer/RenderTypes.h"
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace rm
{
class Renderer;
class AudioWorld;
class ResourceRegistry;
struct ScreenInput
{
    glm::ivec2 pixel{-1, -1};
    bool click = false;
    std::string action;
};

// One live project per renderer. A world can retain markup without a graphics context.
// The renderer must outlive any world that calls prepare().
class WorldScreens
{
public:
    explicit WorldScreens(const std::filesystem::path& root);
    ~WorldScreens();
    // The parent outlives the guest. It owns the shared font bank, renderer and RmlUi session.
    void shareSession(WorldScreens& parent);
#if defined(RM_ENABLE_ASSERTS)
    // Check observed sources between updates and rendering. Returns the number of refreshed surfaces.
    uint32_t reloadChanged(uint32_t& failed);
    [[nodiscard]] uint32_t templateRevision() const;
#endif
    bool open(Guid object, std::string path, int width, int height);
    // Read a local HTML fragment at initialisation, before a graphics context is needed.
    [[nodiscard]] std::string readTemplate(const std::string& path) const;
    bool show(Guid object, std::string_view markup);
    // Apply a presentation transform after any pending document edits, before layout and hit testing.
    bool place(Guid object, std::string_view id, glm::vec2 offset, glm::vec2 scale);
    // One scrolling region per surface. Apply the queued offset after the next document layout.
    bool scroll(Guid object, std::string_view id, float delta, bool reset, std::string_view reveal);
    void focus(Guid object, bool enabled);
    // Feed the focused document each update. Returns duration, 0 during loading, or -1 on failure.
    float video(std::string_view path, float seconds, bool playing, float volume, AudioWorld* audio);
    // A new guest.view image was rendered: documents whose markup shows it redraw on the next prepare().
    void viewRendered();
    [[nodiscard]] const ScreenInput* input(Guid object) const;
    [[nodiscard]] std::string_view focusedMarkup() const;
    void pointer(std::optional<glm::vec2> ndc, float aspect, bool down);
    // Where the last pointer() lies on a guest.view image of the focused document, from -1 to 1 with +Y up. Presentation
    // transforms from place() are not taken into account.
    [[nodiscard]] std::optional<glm::vec2> viewPointer() const;
    // Returns null if there are no screen overrides for this frame.
    WorldScreens* prepare(Renderer& renderer);
    MaterialHandle surface(Guid object, Guid mesh, const glm::mat4& world, const ResourceRegistry& resources,
                           MaterialHandle fallback);
    // Query after collecting the frame's meshes so inactive devices cannot raise the transfer cost.
    [[nodiscard]] bool hasCollectedSurface() const;
    void camera(const Camera& camera);

private:
    struct State;
    std::unique_ptr<State> m_state;
};
} // namespace rm

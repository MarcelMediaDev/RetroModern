// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLShadowMaps.h
//  Description: Shadow map targets for the sun and shadow-casting spot lights: fitting, depth passes and the shadow
//               uniform block and textures read by lit shaders (Shaders/Common/Shadows.glsl).
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/Backend/OpenGL/GLObjects.h"
#include "Engine/Renderer/Camera.h"
#include "Engine/Renderer/RenderTypes.h"

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <array>
#include <cstdint>
#include <span>

namespace rm::gl
{

// What one frame's shadow maps cover. Settings and lights must be valid.
struct ShadowView
{
    ShadowSettings settings;
    Camera camera;
    float aspectRatio = 1.0f;
    bool sunCastsShadows = false;
    glm::vec3 directionToSun{0.0f, 1.0f, 0.0f}; // normalised
    std::span<const Light> spots;               // at most kMaxShadowedSpotLights; index = shadow map layer
};

class GLShadowMaps
{
public:
    // Starts with 1x1 placeholder maps, so lit shaders always have shadow textures bound.
    [[nodiscard]] static GLShadowMaps create();

    // Fits the maps to the view, recreates them when the resolution changes and uploads the shadow block. Returns
    // the number of depth passes to draw: the sun's first (when it casts shadows), then one per spot light.
    [[nodiscard]] uint32_t prepare(const ShadowView& view);
    // Binds the pass's depth target and light matrix and sets depth-only render state. Draw every caster with the
    // Shadow/Depth shader afterwards, applying each material's cull mode.
    void beginPass(uint32_t pass);
    // Restores render state changed by beginPass.
    void endPasses();
    // Uploads a shadow block without shadows.
    void disable();
    // Binds the shadow block and maps for lit shaders.
    void bind() const;

    // GPU memory of the maps and uniform buffers.
    [[nodiscard]] uint64_t textureBytes() const;
    [[nodiscard]] uint64_t bufferBytes() const;

private:
    void resize(uint32_t resolution);

    GLTexture m_sunMap;
    GLTexture m_spotMaps; // 2D array, one layer per shadowed spot light
    GLFramebuffer m_sunTarget;
    std::array<GLFramebuffer, kMaxShadowedSpotLights> m_spotTargets;
    GLSampler m_sampler;
    GLBuffer m_shadowUniforms;
    GLBuffer m_passUniforms;
    uint32_t m_resolution = 0; // of the sun map; spot maps are half

    std::array<glm::mat4, 1 + kMaxShadowedSpotLights> m_passMatrices{};
    bool m_sunPass = false;
    // Whether the uploaded shadow block enables any shadows.
    bool m_active = true;
};

} // namespace rm::gl

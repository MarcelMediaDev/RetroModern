// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/ShaderBindings.h
//  Description: Single source of truth for shader vertex attribute locations and uniform-block binding points
//               (later also texture units). Every shader receives these as #defines, e.g. RM_ATTRIB_POSITION.
// =====================================================================================================================

#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace rm::shader_bindings
{

struct Define
{
    std::string_view name;
    uint32_t value;
};

inline constexpr uint32_t kAttribPosition = 0;
inline constexpr uint32_t kAttribNormal = 1;
inline constexpr uint32_t kAttribUv = 2;
inline constexpr uint32_t kAttribColor = 3;

// Uniform blocks (std140). Frame: camera matrices, set once per frame. Object: per-draw transforms.
// Material: per-material parameters. Grid and Sky: their settings, set once per frame when they are drawn.
// Lights: the frame's light list and lighting mode. Shadows: shadow map matrices and filtering, read by lit
// shaders. ShadowPass: the light's matrix while a shadow map is drawn. Debug: the frame's debug view.
inline constexpr uint32_t kUniformBlockFrame = 0;
inline constexpr uint32_t kUniformBlockObject = 1;
inline constexpr uint32_t kUniformBlockMaterial = 2;
inline constexpr uint32_t kUniformBlockGrid = 3;
inline constexpr uint32_t kUniformBlockSky = 4;
inline constexpr uint32_t kUniformBlockLights = 5;
inline constexpr uint32_t kUniformBlockShadows = 6;
inline constexpr uint32_t kUniformBlockShadowPass = 7;
inline constexpr uint32_t kUniformBlockDebug = 8;
// Ui: the frame size, read by the interface pass.
inline constexpr uint32_t kUniformBlockUi = 9;

// Storage buffers (std430). UiQuads: the interface rectangles of the frame.
inline constexpr uint32_t kStorageBufferUiQuads = 0;

// Texture units.
inline constexpr uint32_t kTextureBaseColor = 0;
inline constexpr uint32_t kTextureSunShadow = 1;
inline constexpr uint32_t kTextureSpotShadows = 2;
// The finished scene image, read by the retro colour pass.
inline constexpr uint32_t kTextureSceneColor = 3;
inline constexpr uint32_t kTextureSceneDepth = 4;
inline constexpr uint32_t kTextureGroundMask = 5;

inline constexpr std::array<Define, 21> kDefines = {{
    {"RM_ATTRIB_POSITION", kAttribPosition},
    {"RM_ATTRIB_NORMAL", kAttribNormal},
    {"RM_ATTRIB_UV", kAttribUv},
    {"RM_ATTRIB_COLOR", kAttribColor},
    {"RM_UBO_FRAME", kUniformBlockFrame},
    {"RM_UBO_OBJECT", kUniformBlockObject},
    {"RM_UBO_MATERIAL", kUniformBlockMaterial},
    {"RM_UBO_GRID", kUniformBlockGrid},
    {"RM_UBO_SKY", kUniformBlockSky},
    {"RM_UBO_LIGHTS", kUniformBlockLights},
    {"RM_UBO_SHADOWS", kUniformBlockShadows},
    {"RM_UBO_SHADOW_PASS", kUniformBlockShadowPass},
    {"RM_UBO_DEBUG", kUniformBlockDebug},
    {"RM_UBO_UI", kUniformBlockUi},
    {"RM_SSBO_UI_QUADS", kStorageBufferUiQuads},
    {"RM_TEX_BASE_COLOR", kTextureBaseColor},
    {"RM_TEX_SUN_SHADOW", kTextureSunShadow},
    {"RM_TEX_SPOT_SHADOWS", kTextureSpotShadows},
    {"RM_TEX_SCENE_COLOR", kTextureSceneColor},
    {"RM_TEX_SCENE_DEPTH", kTextureSceneDepth},
    {"RM_TEX_GROUND_MASK", kTextureGroundMask},
}};

} // namespace rm::shader_bindings

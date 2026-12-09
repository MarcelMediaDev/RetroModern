// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLShadowMaps.cpp
//  Description: Shadow map textures, depth targets, comparison sampler and uniform blocks.
// =====================================================================================================================

#include "Engine/Renderer/Backend/OpenGL/GLShadowMaps.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/ShaderBindings.h"
#include "Engine/Renderer/ShadowFitting.h"

#include <glm/vec4.hpp>

#include <algorithm>
#include <format>

namespace rm::gl
{

namespace
{

// std140 mirror of Shaders/Common/Shadows.glsl.
struct ShadowUniforms
{
    glm::mat4 sunMatrix;
    std::array<glm::mat4, kMaxShadowedSpotLights> spotMatrices;
    glm::vec4 sun;
    std::array<glm::vec4, kMaxShadowedSpotLights> spots;
    glm::vec4 filter;
};
static_assert(sizeof(ShadowUniforms) == 64 * (1 + kMaxShadowedSpotLights) + 16 * (2 + kMaxShadowedSpotLights));
static_assert(kMaxShadowedSpotLights == 4, "Shaders/Common/Shadows.glsl declares kMaxShadowedSpotLights = 4");

// std140 mirror of the ShadowPass block in Shaders/Shadow/Depth.vert.
struct ShadowPassUniforms
{
    glm::mat4 viewProjection;
};
static_assert(sizeof(ShadowPassUniforms) == 64);

// Surfaces are moved this many texels along their normal before the lookup, so they do not shadow themselves.
constexpr float kNormalOffsetTexels = 1.5f;
// Sun shadows fade out over the last part of the shadow distance instead of ending in a visible line.
constexpr float kSunFadeStart = 0.9f;
// Pushes casters away from the light while drawing a map (negative: further under reverse-Z).
constexpr float kDepthBiasSlope = -1.5f;
constexpr float kDepthBiasUnits = -1.0f;

GLFramebuffer createDepthTarget(GLuint texture, GLint layer, std::string_view label)
{
    GLuint id = 0;
    glCreateFramebuffers(1, &id);
    setObjectLabel(GL_FRAMEBUFFER, id, label);
    if (layer < 0)
    {
        glNamedFramebufferTexture(id, GL_DEPTH_ATTACHMENT, texture, 0);
    }
    else
    {
        glNamedFramebufferTextureLayer(id, GL_DEPTH_ATTACHMENT, texture, 0, layer);
    }
    glNamedFramebufferDrawBuffer(id, GL_NONE);
    glNamedFramebufferReadBuffer(id, GL_NONE);
    const GLenum status = glCheckNamedFramebufferStatus(id, GL_FRAMEBUFFER);
    RM_ASSERT(status == GL_FRAMEBUFFER_COMPLETE, "Shadow map target is incomplete");
    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        RM_LOG_ERROR("Renderer", "{} is incomplete (status 0x{:X})", label, status);
    }
    return GLFramebuffer(id);
}

uint32_t spotResolution(uint32_t resolution)
{
    return std::max(resolution / 2, 1u);
}

} // namespace

GLShadowMaps GLShadowMaps::create()
{
    GLShadowMaps maps;
    GLuint sampler = 0;
    glCreateSamplers(1, &sampler);
    maps.m_sampler = GLSampler(sampler);
    glSamplerParameteri(sampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glSamplerParameteri(sampler, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(sampler, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // Lit when the surface is at least as close to the light as the nearest caster (reverse-Z: larger is closer).
    glSamplerParameteri(sampler, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glSamplerParameteri(sampler, GL_TEXTURE_COMPARE_FUNC, GL_GEQUAL);
    setObjectLabel(GL_SAMPLER, sampler, "Shadow sampler");

    maps.m_shadowUniforms = createDynamicBuffer(sizeof(ShadowUniforms), "Shadow uniforms");
    maps.m_passUniforms = createDynamicBuffer(sizeof(ShadowPassUniforms), "Shadow pass uniforms");
    maps.resize(1);
    maps.disable();
    return maps;
}

void GLShadowMaps::resize(uint32_t resolution)
{
    if (resolution == m_resolution)
    {
        return;
    }
    m_resolution = resolution;
    m_sunMap = createTexture2D(resolution, resolution, 1, GL_DEPTH_COMPONENT32F, "Sun shadow map");
    m_sunTarget = createDepthTarget(m_sunMap.id(), -1, "Sun shadow target");

    const auto spotSize = static_cast<GLsizei>(spotResolution(resolution));
    GLuint spotMaps = 0;
    glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &spotMaps);
    glTextureStorage3D(spotMaps, 1, GL_DEPTH_COMPONENT32F, spotSize, spotSize,
                       static_cast<GLsizei>(kMaxShadowedSpotLights));
    setObjectLabel(GL_TEXTURE, spotMaps, "Spot shadow maps");
    m_spotMaps = GLTexture(spotMaps);
    for (std::size_t layer = 0; layer < m_spotTargets.size(); ++layer)
    {
        m_spotTargets[layer] =
            createDepthTarget(spotMaps, static_cast<GLint>(layer), std::format("Spot shadow target {}", layer));
    }
}

uint32_t GLShadowMaps::prepare(const ShadowView& view)
{
    RM_ASSERT(view.spots.size() <= kMaxShadowedSpotLights, "Too many shadowed spot lights");
    resize(view.settings.resolution);
    m_active = true;
    const uint32_t spotSize = spotResolution(m_resolution);

    ShadowUniforms data{};
    data.filter = glm::vec4(view.settings.soft ? 1.0f : 0.0f, 1.0f / static_cast<float>(m_resolution),
                            1.0f / static_cast<float>(spotSize), 0.0f);
    uint32_t passCount = 0;
    m_sunPass = view.sunCastsShadows;
    if (m_sunPass)
    {
        const SunShadowFit fit =
            fitSunShadow(view.camera, view.aspectRatio, view.directionToSun, view.settings.distance, m_resolution);
        data.sunMatrix = fit.matrix;
        data.sun = glm::vec4(1.0f, fit.texelSize * kNormalOffsetTexels, view.settings.distance * kSunFadeStart,
                             view.settings.distance);
        m_passMatrices[passCount++] = fit.matrix;
    }
    for (std::size_t layer = 0; layer < view.spots.size(); ++layer)
    {
        const Light& spot = view.spots[layer];
        const SpotShadowFit fit = fitSpotShadow(spot, spotSize);
        data.spotMatrices[layer] = fit.matrix;
        data.spots[layer] = glm::vec4(spot.position, fit.texelSizePerMetre * kNormalOffsetTexels);
        m_passMatrices[passCount++] = fit.matrix;
    }
    glNamedBufferSubData(m_shadowUniforms.id(), 0, sizeof(ShadowUniforms), &data);
    return passCount;
}

void GLShadowMaps::beginPass(uint32_t pass)
{
    const bool sun = m_sunPass && pass == 0;
    const GLuint target = sun ? m_sunTarget.id() : m_spotTargets[pass - (m_sunPass ? 1 : 0)].id();
    const auto size = static_cast<GLsizei>(sun ? m_resolution : spotResolution(m_resolution));

    glBindFramebuffer(GL_FRAMEBUFFER, target);
    glViewport(0, 0, size, size);
    glDepthMask(GL_TRUE);
    constexpr float kFarDepth = 0.0f;
    glClearNamedFramebufferfv(target, GL_DEPTH, 0, &kFarDepth);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_GREATER);
    glFrontFace(GL_CCW);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(kDepthBiasSlope, kDepthBiasUnits);

    const ShadowPassUniforms passData{m_passMatrices[pass]};
    glNamedBufferSubData(m_passUniforms.id(), 0, sizeof(ShadowPassUniforms), &passData);
    glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockShadowPass, m_passUniforms.id());
}

void GLShadowMaps::endPasses()
{
    glDisable(GL_POLYGON_OFFSET_FILL);
}

void GLShadowMaps::disable()
{
    if (!m_active)
    {
        return;
    }
    m_active = false;
    m_sunPass = false;
    const ShadowUniforms data{};
    glNamedBufferSubData(m_shadowUniforms.id(), 0, sizeof(ShadowUniforms), &data);
}

uint64_t GLShadowMaps::textureBytes() const
{
    constexpr uint64_t kBytesPerTexel = 4; // GL_DEPTH_COMPONENT32F
    const uint64_t sun = uint64_t{m_resolution} * m_resolution;
    const uint64_t spot = uint64_t{spotResolution(m_resolution)} * spotResolution(m_resolution);
    return (sun + spot * kMaxShadowedSpotLights) * kBytesPerTexel;
}

uint64_t GLShadowMaps::bufferBytes() const
{
    return sizeof(ShadowUniforms) + sizeof(ShadowPassUniforms);
}

void GLShadowMaps::bind() const
{
    glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockShadows, m_shadowUniforms.id());
    glBindTextureUnit(shader_bindings::kTextureSunShadow, m_sunMap.id());
    glBindTextureUnit(shader_bindings::kTextureSpotShadows, m_spotMaps.id());
    glBindSampler(shader_bindings::kTextureSunShadow, m_sampler.id());
    glBindSampler(shader_bindings::kTextureSpotShadows, m_sampler.id());
}

} // namespace rm::gl

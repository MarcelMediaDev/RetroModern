// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Path.cpp
//  Description: Implementation of paths.
// =====================================================================================================================
#include "Engine/Geometry/Path.h"

#include "Engine/Geometry/Sweep.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/vec2.hpp>

#include <algorithm>
#include <cmath>

namespace rm::geometry
{

namespace
{

constexpr float kSampleStepMetres = 1.0f;
constexpr std::size_t kMaxSamples = 1200;
constexpr std::size_t kMaxPosts = 500;
constexpr float kMinSegmentMetres = 1.0e-3f;
constexpr float kRoadThickness = 0.15f;
constexpr float kFoundationMetres = 0.3f; // a wall's depth below the ground, so slopes show no gaps
constexpr float kRoadLiftMetres =
    0.03f; // a road's surface lies this far above its points, so never in the ground's plane
constexpr float kPostSizeMetres = 0.14f;
constexpr float kRailSizeMetres = 0.08f;

constexpr std::array<PathProfileInfo, 4> kProfiles{{
    {PathProfile::Road,
     "road",
     "Road",
     "A flat strip of ground, such as a road or a path.",
     // A road has no height, but the value must lie in the Height property's range and is kept when the kind changes.
     {.profile = PathProfile::Road,
      .width = 4.0f,
      .height = 1.0f,
      .postSpacing = 2.0f,
      .closed = false,
      .followGround = true},
     {"Surface", "Edges", "Underside", nullptr}},
    {PathProfile::Wall,
     "wall",
     "Wall",
     "A solid wall.",
     {.profile = PathProfile::Wall,
      .width = 0.4f,
      .height = 2.5f,
      .postSpacing = 2.0f,
      .closed = false,
      .followGround = true},
     {"Top", "Sides", "Underside", nullptr}},
    {PathProfile::Fence,
     "fence",
     "Fence",
     "Posts joined by two rails.",
     {.profile = PathProfile::Fence,
      .width = 0.1f,
      .height = 1.2f,
      .postSpacing = 2.0f,
      .closed = false,
      .followGround = true},
     {"Rails", "Posts", nullptr, nullptr}},
    {PathProfile::Boundary,
     "boundary",
     "Boundary",
     "A low strip that marks the edge of an area, such as a kerb or a hedge row.",
     {.profile = PathProfile::Boundary,
      .width = 0.3f,
      .height = 0.4f,
      .postSpacing = 2.0f,
      .closed = false,
      .followGround = true},
     {"Top", "Sides", "Underside", nullptr}},
}};

glm::vec3 catmullRom(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, float t)
{
    const float t2 = t * t;
    const float t3 = t2 * t;
    return 0.5f * ((2.0f * p1) + (-p0 + p2) * t + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
                   (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
}

// The direction of travel at sample `index`, horizontal-safe: never zero.
glm::vec3 tangentAt(std::span<const glm::vec3> samples, std::size_t index, bool closed)
{
    const std::size_t count = samples.size();
    const glm::vec3& before = index > 0 ? samples[index - 1] : (closed ? samples[count - 1] : samples[index]);
    const glm::vec3& after = index + 1 < count ? samples[index + 1] : (closed ? samples[0] : samples[index]);
    glm::vec3 tangent = after - before;
    if (glm::dot(tangent, tangent) < 1.0e-12f)
    {
        return {0.0f, 0.0f, -1.0f};
    }
    return glm::normalize(tangent);
}

glm::vec3 rightOf(const glm::vec3& tangent)
{
    glm::vec3 right = glm::cross(tangent, glm::vec3(0.0f, 1.0f, 0.0f));
    if (glm::dot(right, right) < 1.0e-8f)
    {
        right = glm::cross(tangent, glm::vec3(0.0f, 0.0f, -1.0f)); // straight up or down: any sideways direction
    }
    return glm::normalize(right);
}

// Samples with no two on top of each other.
std::vector<glm::vec3> withoutRepeats(std::vector<glm::vec3> samples, bool closed)
{
    std::vector<glm::vec3> result;
    for (const glm::vec3& sample : samples)
    {
        if (result.empty() || glm::distance(result.back(), sample) > kMinSegmentMetres)
        {
            result.push_back(sample);
        }
    }
    if (closed && result.size() > 1 && glm::distance(result.front(), result.back()) <= kMinSegmentMetres)
    {
        result.pop_back();
    }
    return result;
}

// Moves `section` (right, up) along the samples, with its faces in `edgeSlots` (edge k joins section point k and k + 1)
// and its ends in `capSlot`.
void appendSweep(PolyMesh& mesh, std::span<const glm::vec3> samples, bool closed, std::span<const glm::vec2> section,
                 std::span<const SurfaceSlot> edgeSlots, SurfaceSlot capSlot)
{
    const std::size_t count = samples.size();
    const std::size_t sides = section.size();
    std::vector<uint32_t> rings(count * sides);
    for (std::size_t sample = 0; sample < count; ++sample)
    {
        const glm::vec3 right = rightOf(tangentAt(samples, sample, closed));
        for (std::size_t point = 0; point < sides; ++point)
        {
            rings[sample * sides + point] =
                mesh.addVertex(samples[sample] + right * section[point].x + glm::vec3(0.0f, section[point].y, 0.0f));
        }
    }
    const std::size_t spans = closed ? count : count - 1;
    for (std::size_t sample = 0; sample < spans; ++sample)
    {
        const std::size_t next = (sample + 1) % count;
        for (std::size_t edge = 0; edge < sides; ++edge)
        {
            const std::size_t after = (edge + 1) % sides;
            const std::array<uint32_t, 4> loop{rings[sample * sides + edge], rings[next * sides + edge],
                                               rings[next * sides + after], rings[sample * sides + after]};
            mesh.addFace(loop, edgeSlots[edge]);
        }
    }
    if (!closed)
    {
        std::vector<uint32_t> start(rings.begin(), rings.begin() + static_cast<std::ptrdiff_t>(sides));
        std::vector<uint32_t> end(rings.end() - static_cast<std::ptrdiff_t>(sides), rings.end());
        std::ranges::reverse(end);
        mesh.addFace(start, capSlot);
        mesh.addFace(end, capSlot);
    }
}

std::vector<glm::vec3> placed(std::vector<glm::vec3> samples, const PathParams& params, const GroundHeight& ground)
{
    if (!params.followGround || !ground)
    {
        return samples;
    }
    for (glm::vec3& sample : samples)
    {
        if (const std::optional<float> height = ground(sample))
        {
            sample.y = *height;
        }
    }
    return samples;
}

void appendSolid(PolyMesh& mesh, std::span<const glm::vec3> samples, const PathParams& params, float depth, float top)
{
    const float half = std::clamp(params.width, 0.02f, kMaxPathSize) * 0.5f;
    const std::array<glm::vec2, 4> section{{{-half, -depth}, {half, -depth}, {half, top}, {-half, top}}};
    const std::array<SurfaceSlot, 4> slots{SurfaceSlot::Bottom, SurfaceSlot::Sides, SurfaceSlot::Top,
                                           SurfaceSlot::Sides};
    appendSweep(mesh, samples, params.closed, section, slots, SurfaceSlot::Sides);
}

void appendFence(PolyMesh& mesh, std::span<const glm::vec3> samples, const PathParams& params)
{
    const float height = std::clamp(params.height, 0.1f, kMaxPathSize);
    // Rails: two thin bars along the whole path.
    constexpr float kHalfRail = kRailSizeMetres * 0.5f;
    for (const float level : {0.45f, 0.8f})
    {
        const float centre = height * level;
        const std::array<glm::vec2, 4> section{{{-kHalfRail, centre - kHalfRail},
                                                {kHalfRail, centre - kHalfRail},
                                                {kHalfRail, centre + kHalfRail},
                                                {-kHalfRail, centre + kHalfRail}}};
        const std::array<SurfaceSlot, 4> slots{SurfaceSlot::Top, SurfaceSlot::Top, SurfaceSlot::Top, SurfaceSlot::Top};
        appendSweep(mesh, samples, params.closed, section, slots, SurfaceSlot::Top);
    }

    // Posts: evenly spaced along the length, the first and (on an open fence) the last at its ends.
    const std::size_t spans = params.closed ? samples.size() : samples.size() - 1;
    std::vector<float> along(samples.size() + 1, 0.0f);
    for (std::size_t index = 0; index < spans; ++index)
    {
        along[index + 1] = along[index] + glm::distance(samples[index], samples[(index + 1) % samples.size()]);
    }
    const float total = along[spans];
    const float spacing = std::max(params.postSpacing, 0.2f);
    const std::size_t postSpans =
        std::clamp<std::size_t>(static_cast<std::size_t>(std::ceil(total / spacing)), 1, kMaxPosts);
    const std::size_t posts = params.closed ? postSpans : postSpans + 1;
    const std::array<glm::vec2, 4> outline{{{-kPostSizeMetres * 0.5f, -kPostSizeMetres * 0.5f},
                                            {kPostSizeMetres * 0.5f, -kPostSizeMetres * 0.5f},
                                            {kPostSizeMetres * 0.5f, kPostSizeMetres * 0.5f},
                                            {-kPostSizeMetres * 0.5f, kPostSizeMetres * 0.5f}}};
    const std::array<SurfaceSlot, 4> postSlots{SurfaceSlot::Sides, SurfaceSlot::Sides, SurfaceSlot::Sides,
                                               SurfaceSlot::Sides};
    std::size_t span = 0;
    for (std::size_t post = 0; post < posts; ++post)
    {
        const float at = total * static_cast<float>(post) / static_cast<float>(postSpans);
        while (span + 1 < spans && along[span + 1] < at)
        {
            ++span;
        }
        const float spanLength = std::max(along[span + 1] - along[span], 1.0e-6f);
        const float t = std::clamp((at - along[span]) / spanLength, 0.0f, 1.0f);
        const glm::vec3 position = glm::mix(samples[span], samples[(span + 1) % samples.size()], t);
        const glm::vec3 tangent = tangentAt(samples, span, params.closed);
        const glm::vec3 right = rightOf(tangent);
        const OutlineFrame frame{
            .origin = position - glm::vec3(0.0f, kFoundationMetres, 0.0f),
            .u = right,
            .v = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), right),
        };
        appendExtrusion(mesh, outline, frame, height + kFoundationMetres, SurfaceSlot::Sides, postSlots);
    }
}

} // namespace

std::span<const PathProfileInfo> pathProfiles()
{
    return kProfiles;
}

const PathProfileInfo& pathProfileInfo(PathProfile profile)
{
    return kProfiles[static_cast<std::size_t>(profile)];
}

std::vector<glm::vec3> sampleCurve(std::span<const glm::vec3> points, bool closed, float step, std::size_t maxSamples)
{
    const std::size_t count = points.size();
    if (count < 2)
    {
        return {points.begin(), points.end()};
    }
    float length = 0.0f;
    const std::size_t spans = closed ? count : count - 1;
    for (std::size_t index = 0; index < spans; ++index)
    {
        length += glm::distance(points[index], points[(index + 1) % count]);
    }
    const float spacing = std::max(step, length / static_cast<float>(std::max<std::size_t>(maxSamples, 2)));
    const auto at = [&](std::ptrdiff_t index) -> const glm::vec3&
    {
        const auto size = static_cast<std::ptrdiff_t>(count);
        if (closed)
        {
            return points[static_cast<std::size_t>(((index % size) + size) % size)];
        }
        return points[static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(index, 0, size - 1))];
    };
    std::vector<glm::vec3> samples;
    for (std::size_t index = 0; index < spans; ++index)
    {
        const auto i = static_cast<std::ptrdiff_t>(index);
        const auto pieces =
            static_cast<std::size_t>(std::clamp(std::ceil(glm::distance(at(i), at(i + 1)) / spacing), 1.0f, 64.0f));
        for (std::size_t piece = 0; piece < pieces; ++piece)
        {
            samples.push_back(catmullRom(at(i - 1), at(i), at(i + 1), at(i + 2),
                                         static_cast<float>(piece) / static_cast<float>(pieces)));
        }
    }
    if (!closed)
    {
        samples.push_back(points.back());
    }
    return samples;
}

PolyMesh buildPath(const PathParams& params, std::span<const glm::vec3> points, const GroundHeight& ground)
{
    PolyMesh mesh;
    if (points.size() < 2)
    {
        return mesh;
    }
    std::vector<glm::vec3> samples = withoutRepeats(
        placed(sampleCurve(points, params.closed, kSampleStepMetres, kMaxSamples), params, ground), params.closed);
    if (samples.size() < 2 || (params.closed && samples.size() < 3))
    {
        return mesh;
    }
    const bool following = params.followGround;
    const float height = std::clamp(params.height, 0.05f, kMaxPathSize);
    switch (params.profile)
    {
    case PathProfile::Road:
        appendSolid(mesh, samples, params, kRoadThickness - kRoadLiftMetres, kRoadLiftMetres);
        break;
    case PathProfile::Wall:
    case PathProfile::Boundary:
        appendSolid(mesh, samples, params, following ? kFoundationMetres : 0.0f, height);
        break;
    case PathProfile::Fence:
        appendFence(mesh, samples, params);
        break;
    }
    return mesh;
}

} // namespace rm::geometry
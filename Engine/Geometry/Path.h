// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Path.h
//  Description: Paths: roads, walls, fences and boundaries swept along a smooth curve through control points. CPU only.
// =====================================================================================================================
#pragma once

#include "Engine/Geometry/PolyMesh.h"

#include <glm/vec3.hpp>

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <vector>

namespace rm::geometry
{

inline constexpr float kMaxPathSize = 50.0f; // metres, for widths and heights

enum class PathProfile : uint8_t
{
    Road,     // a flat strip
    Wall,     // a solid wall
    Fence,    // posts with two rails
    Boundary, // a low strip, such as a kerb or a hedge row
};

// What makes a path: the profile swept along it and how it is placed. The control points are not part of this: they
// are the path object's child objects.
struct PathParams
{
    PathProfile profile = PathProfile::Road;
    float width = 4.0f;       // metres: a road's width, a wall's or boundary's thickness (fences ignore it)
    float height = 2.5f;      // metres: a wall's, fence's or boundary's height (roads ignore it)
    float postSpacing = 2.0f; // metres between a fence's posts, about
    bool closed = false;      // the last point joins the first
    bool followGround = true; // lie on the ground below (see GeometrySystem) instead of at the points' own heights

    bool operator==(const PathParams&) const = default;
};

struct PathProfileInfo
{
    PathProfile profile;
    const char* name;    // stored in files and used by tests
    const char* label;   // shown to the user
    const char* tooltip;
    PathParams defaults;
    std::array<const char*, kSurfaceSlotCount> slotNames; // by SurfaceSlot; null: not used
};

[[nodiscard]] std::span<const PathProfileInfo> pathProfiles();
[[nodiscard]] const PathProfileInfo& pathProfileInfo(PathProfile profile);

// The height (in the path's space) of the ground below a point, or empty when there is none there.
using GroundHeight = std::function<std::optional<float>(const glm::vec3& point)>;

// A smooth curve (Catmull-Rom) through `points`, as a polyline with about `step` metres between samples and at most
// `maxSamples` of them; the points themselves are samples.
[[nodiscard]] std::vector<glm::vec3> sampleCurve(std::span<const glm::vec3> points, bool closed, float step,
                                                 std::size_t maxSamples);

// The solid for the path through `points` (in the path's own space): faces in the slots the profile names. Empty (no
// faces) when there are fewer than two points or they all lie in one place.
[[nodiscard]] PolyMesh buildPath(const PathParams& params, std::span<const glm::vec3> points, const GroundHeight& ground);

} // namespace rm::geometry
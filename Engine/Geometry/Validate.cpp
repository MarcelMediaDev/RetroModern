// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Validate.cpp
//  Description: Polygon mesh validation.
// =====================================================================================================================

#include "Engine/Geometry/Validate.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <algorithm>
#include <cmath>

namespace rm::geometry
{

Result<void> validate(const PolyMesh& mesh, const ValidationLimits& limits)
{
    if (mesh.faces.empty())
    {
        return makeError(ErrorCode::InvalidArgument, "The shape has no faces");
    }
    if (mesh.faces.size() > limits.maxFaces || mesh.positions.size() > limits.maxVertices)
    {
        return makeError(ErrorCode::InvalidArgument,
                         "The shape has too much detail ({} faces, at most {} are allowed)", mesh.faces.size(),
                         limits.maxFaces);
    }
    for (std::size_t i = 0; i < mesh.positions.size(); ++i)
    {
        const glm::vec3& p = mesh.positions[i];
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
        {
            return makeError(ErrorCode::InvalidArgument, "Point {} is not a finite position", i);
        }
    }

    uint32_t cornerCount = 0;
    for (std::size_t face = 0; face < mesh.faces.size(); ++face)
    {
        const PolyFace& f = mesh.faces[face];
        if (f.first != cornerCount || f.count < 3 || f.first + f.count > mesh.corners.size())
        {
            return makeError(ErrorCode::InvalidArgument, "Face {} has a broken list of points", face);
        }
        cornerCount += f.count;
        if (f.slot >= kSurfaceSlotCount)
        {
            return makeError(ErrorCode::InvalidArgument, "Face {} uses surface {} which does not exist", face,
                             static_cast<uint32_t>(f.slot));
        }
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        for (const uint32_t vertex : loop)
        {
            if (vertex >= mesh.positions.size())
            {
                return makeError(ErrorCode::InvalidArgument, "Face {} refers to point {} which does not exist", face,
                                 vertex);
            }
        }
        for (std::size_t i = 0; i < loop.size(); ++i)
        {
            if (std::ranges::count(loop, loop[i]) > 1)
            {
                return makeError(ErrorCode::InvalidArgument, "Face {} uses the same point twice", face);
            }
        }
        if (glm::length(faceAreaNormal(mesh, face)) < 1.0e-6f)
        {
            return makeError(ErrorCode::InvalidArgument, "Face {} is flat or has no area", face);
        }
    }
    if (cornerCount != mesh.corners.size())
    {
        return makeError(ErrorCode::InvalidArgument, "The shape's list of face points does not match its faces");
    }
    return {};
}

} // namespace rm::geometry

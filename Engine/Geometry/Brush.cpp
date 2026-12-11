// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Brush.cpp
//  Description: Implementation of the brush maths.
// =====================================================================================================================
#include "Engine/Geometry/Brush.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace rm::geometry
{

namespace
{

constexpr float kSmoothRate = 6.0f;   // how fast Smooth and Flatten approach their goal at strength 1, per second
constexpr float kMinMove = 1.0e-6f;
constexpr float kMinFaceArea = 1.0e-4f; // twice the area; validate() rejects faces below 1e-6

float catchUp(float rate, float seconds, float weight)
{
    // Approaches the goal without passing it, however long the step.
    return 1.0f - std::exp(-rate * seconds * weight);
}

glm::vec3 pointNormal(const PolyMesh& mesh, const MeshLinks& links, uint32_t point)
{
    glm::vec3 sum(0.0f);
    for (const uint32_t face : links.faces(point))
    {
        sum += faceAreaNormal(mesh, face);
    }
    const float length = glm::length(sum);
    return length > 1.0e-8f ? sum / length : glm::vec3(0.0f, 1.0f, 0.0f);
}

// Twice the area of the face when `moved` points have their new positions.
float movedFaceArea(const PolyMesh& mesh, std::size_t face, const std::unordered_map<uint32_t, glm::vec3>& moved)
{
    const std::span<const uint32_t> loop = mesh.faceCorners(face);
    const auto position = [&](uint32_t point)
    {
        const auto found = moved.find(point);
        return found != moved.end() ? found->second : mesh.positions[point];
    };
    // A fan from the first point; measured from it so the size of the coordinates does not cost precision.
    const glm::vec3 first = position(loop[0]);
    glm::vec3 sum(0.0f);
    for (std::size_t i = 1; i + 1 < loop.size(); ++i)
    {
        sum += glm::cross(position(loop[i]) - first, position(loop[i + 1]) - first);
    }
    return glm::length(sum);
}

} // namespace

float brushWeight(float distance, float radius, float softness)
{
    if (radius <= 0.0f || distance >= radius)
    {
        return 0.0f;
    }
    const float inner = radius * (1.0f - std::clamp(softness, 0.0f, 1.0f));
    if (distance <= inner)
    {
        return 1.0f;
    }
    const float t = (radius - distance) / (radius - inner);
    return t * t * (3.0f - 2.0f * t);
}

MeshLinks::MeshLinks(const PolyMesh& mesh)
    : m_neighbours(mesh.positions.size())
    , m_faces(mesh.positions.size())
    , m_faceCount(mesh.faces.size())
{
    for (std::size_t face = 0; face < mesh.faces.size(); ++face)
    {
        const std::span<const uint32_t> loop = mesh.faceCorners(face);
        for (std::size_t i = 0; i < loop.size(); ++i)
        {
            const uint32_t point = loop[i];
            const uint32_t next = loop[(i + 1) % loop.size()];
            m_faces[point].push_back(static_cast<uint32_t>(face));
            for (const auto& [from, to] : {std::pair{point, next}, std::pair{next, point}})
            {
                std::vector<uint32_t>& list = m_neighbours[from];
                if (std::ranges::find(list, to) == list.end())
                {
                    list.push_back(to);
                }
            }
        }
    }
}

bool MeshLinks::matches(const PolyMesh& mesh) const
{
    return m_neighbours.size() == mesh.positions.size() && m_faceCount == mesh.faces.size();
}

std::vector<PointMove> brushStep(const PolyMesh& mesh, const MeshLinks& links, const BrushSettings& settings,
                                 const glm::vec3& centre, const glm::vec3& anchor, const glm::vec3& normal,
                                 float seconds)
{
    std::unordered_map<uint32_t, glm::vec3> moved;
    const float sign = settings.invert ? -1.0f : 1.0f;
    for (uint32_t point = 0; point < mesh.positions.size(); ++point)
    {
        if (links.faces(point).empty())
        {
            continue;
        }
        const glm::vec3& position = mesh.positions[point];
        const float weight = brushWeight(glm::distance(position, centre), settings.radius, settings.softness);
        if (weight <= 0.0f)
        {
            continue;
        }
        glm::vec3 target = position;
        switch (settings.kind)
        {
        case BrushKind::Raise:
            target = position + normal * (sign * settings.strength * seconds * weight);
            break;
        case BrushKind::Inflate:
            target = position + pointNormal(mesh, links, point) * (sign * settings.strength * seconds * weight);
            break;
        case BrushKind::Smooth:
        {
            const std::vector<uint32_t>& around = links.neighbours(point);
            if (around.empty())
            {
                break;
            }
            glm::vec3 average(0.0f);
            for (const uint32_t other : around)
            {
                average += mesh.positions[other];
            }
            average /= static_cast<float>(around.size());
            target = glm::mix(position, average, catchUp(kSmoothRate * settings.strength, seconds, weight));
            break;
        }
        case BrushKind::Flatten:
        {
            const float height = glm::dot(position - anchor, normal);
            target = position - normal * (height * catchUp(kSmoothRate * settings.strength, seconds, weight));
            break;
        }
        }
        if (glm::distance(target, position) > kMinMove)
        {
            moved.emplace(point, target);
        }
    }
    if (moved.empty())
    {
        return {};
    }
    // A step that would flatten a face to nothing is skipped as a whole.
    for (const auto& [point, position] : moved)
    {
        for (const uint32_t face : links.faces(point))
        {
            const float before = glm::length(faceAreaNormal(mesh, face));
            const float after = movedFaceArea(mesh, face, moved);
            if (after < kMinFaceArea && after < before)
            {
                return {};
            }
        }
    }
    std::vector<PointMove> result;
    result.reserve(moved.size());
    for (const auto& [point, position] : moved)
    {
        result.push_back(PointMove{.point = point, .position = position});
    }
    std::ranges::sort(result, {}, &PointMove::point);
    return result;
}

} // namespace rm::geometry
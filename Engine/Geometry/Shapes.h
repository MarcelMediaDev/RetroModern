// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Shapes.h
//  Description: The parameters of a procedural shape and the table of shape kinds with their generators. Every shape
//               lives in a box of `size` (width along X, height along Y, length along Z) with its origin at the middle
//               of the bottom, so a shape placed on the ground or another shape sits on it.
// =====================================================================================================================

#pragma once

#include "Engine/Geometry/PolyMesh.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstdint>
#include <span>

namespace rm::geometry
{

// Declared in menu order after Box and Ramp, which keep their values from earlier versions.
enum class ShapeKind : uint8_t
{
    Box,
    Ramp,
    Plane,
    Sphere,
    Cylinder,
    Wedge,
    CurvedRamp,
    Stairs,
    Steps,
    Wall,
    Platform,
    Pillar,
    Arch,
};

// What a wall has cut into it. An Arch shape always has an arched opening.
enum class OpeningKind : uint8_t
{
    None,
    Door,
    Window,
    Arch,
};

// Limits of every size, in metres.
inline constexpr float kMinShapeSize = 0.05f;
inline constexpr float kMaxShapeSize = 200.0f;

// Everything that decides what a procedural shape looks like. Two shapes with equal parameters have equal geometry.
// Every shape uses `kind` and `size` (width X, height Y, length Z, origin at the bottom centre); the other values
// are used by some kinds only (see ShapeInfo::parameters) and are clamped to sensible limits when the shape is made.
struct ShapeParams
{
    ShapeKind kind = ShapeKind::Box;
    glm::vec3 size{1.0f};

    int32_t steps = 8;                       // Stairs, Steps
    float thickness = 0.12f;                 // Steps: the height of each slab
    OpeningKind opening = OpeningKind::None; // Wall
    float openingWidth = 1.0f;               // Wall, Arch
    float openingHeight = 2.0f;              // Wall, Arch: the top of the opening, arch included
    float openingSill = 0.9f;                // Wall with a window: height of the window's lower edge
    float angleDegrees = 90.0f;              // CurvedRamp: how far it turns
    float laneWidth = 2.0f;                  // CurvedRamp: how wide the slope is, across its turn
    int32_t segments = 12;                   // Sphere, Cylinder, Pillar: sides around
    float detail = 1.0f;                     // Plane, Platform: the size of a face on the top, in metres
    bool square = false;                     // Pillar: square instead of round
    bool baseAndCap = true;                  // Pillar: a wider base and cap

    bool operator==(const ShapeParams&) const = default;
};

// Which of the optional ShapeParams a kind uses; the inspector shows only these.
enum class ShapeParameter : uint8_t
{
    Steps,
    Thickness,
    Opening,
    OpeningSize,
    CurveAngle,
    LaneWidth,
    Segments,
    Detail,
    Square,
    BaseAndCap,
};

// What a shape kind is called, what it does, and how to make it.
struct ShapeInfo
{
    ShapeKind kind;
    const char* name;     // the key in files, e.g. "Ramp"
    const char* label;    // shown to users
    const char* tooltip;  // plain-language explanation
    ShapeParams defaults; // a new shape of this kind
    // Names of the four surface slots for this shape (Top, Sides, Bottom, Trim); null for a slot the shape does not
    // use.
    const char* slotNames[kSurfaceSlotCount];
};

// Every kind, in menu order.
[[nodiscard]] std::span<const ShapeInfo> shapeKinds();
[[nodiscard]] const ShapeInfo& shapeInfo(ShapeKind kind);
// Whether `kind` uses `parameter`.
[[nodiscard]] bool usesParameter(ShapeKind kind, ShapeParameter parameter);

// Whether `kind` climbs in a straight line from its back (+Z) up to its front (-Z). Its slope is not stored: it is
// the angle of height over length.
[[nodiscard]] bool hasSlope(ShapeKind kind);
[[nodiscard]] float slopeDegrees(const glm::vec3& size);
// The height that gives a shape `length` long a slope of `degrees`, within the size limits.
[[nodiscard]] float heightForSlope(float length, float degrees);
// The shape's faces. Size components outside [kMinShapeSize, kMaxShapeSize] are clamped, so the result is always
// valid for finite sizes.
[[nodiscard]] PolyMesh generateShape(const ShapeParams& params);

// The width (X) and length (Z) of the box that a curved ramp turning through `angleDegrees` with a lane `laneWidth`
// wide fills when its outer edge is a circle of `outerRadius`. Scene files before version 4 stored curved ramps that
// way.
[[nodiscard]] glm::vec2 circularCurvedRampFootprint(float angleDegrees, float outerRadius, float laneWidth);

} // namespace rm::geometry

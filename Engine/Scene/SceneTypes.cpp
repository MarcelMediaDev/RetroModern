// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/SceneTypes.cpp
//  Description: Metadata of the built-in components and the scene environment's settings types.
// =====================================================================================================================

#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/RenderComponents.h"

#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>

namespace rm
{

namespace
{

constexpr std::string_view kObjectDocs = "Documentation/Developer/Scene.md#what-every-object-has";
constexpr std::string_view kRenderDocs = "Documentation/Developer/Scene.md#drawing-a-scene";
constexpr float kMaxConeAngle = glm::half_pi<float>() - 0.001f;

void registerObjectComponents(ComponentRegistry& registry)
{
    registry
        .addComponent<MetadataComponent>({.name = "Metadata",
                                          .displayName = "Object",
                                          .description = "The object's name and whether it is active.",
                                          .category = "General",
                                          .docLink = std::string(kObjectDocs)})
        .property("name", "Name", &MetadataComponent::name, {.tooltip = "Shown in the hierarchy."})
        .property("active", "Active", &MetadataComponent::active,
                  {.tooltip = "Inactive objects and everything below them are not drawn."});

    registry
        .addComponent<TransformComponent>({.name = "Transform",
                                           .displayName = "Transform",
                                           .description = "Position, rotation and scale relative to the parent.",
                                           .category = "General",
                                           .docLink = std::string(kObjectDocs)})
        .property("position", "Position", &TransformComponent::position, {.tooltip = "In metres."})
        .property("rotation", "Rotation", &TransformComponent::rotation)
        .property("scale", "Scale", &TransformComponent::scale);
}

void registerRenderComponents(ComponentRegistry& registry)
{
    registry
        .addComponent<MeshRendererComponent>({.name = "MeshRenderer",
                                              .displayName = "Mesh Renderer",
                                              .description = "Draws a mesh with a material.",
                                              .category = "Rendering",
                                              .docLink = std::string(kRenderDocs)})
        .property("mesh", "Mesh", &MeshRendererComponent::mesh, {.tooltip = "The shape to draw."})
        .property("material", "Material", &MeshRendererComponent::material, {.tooltip = "How its surface looks."});

    registry
        .addComponent<CameraComponent>({.name = "Camera",
                                        .displayName = "Camera",
                                        .description = "A view into the scene along the object's -Z axis.",
                                        .category = "Rendering",
                                        .docLink = std::string(kRenderDocs)})
        .property("verticalFov", "Field of View", &CameraComponent::verticalFov,
                  {.tooltip = "Vertical, in radians.", .minimum = 0.01f, .maximum = glm::pi<float>() - 0.01f})
        .property("nearPlane", "Near Plane", &CameraComponent::nearPlane,
                  {.tooltip = "Closest visible distance in metres.", .minimum = 0.0001f})
        .property("farPlane", "Far Plane", &CameraComponent::farPlane,
                  {.tooltip = "Farthest visible distance in metres."})
        .property("primary", "Primary", &CameraComponent::primary,
                  {.tooltip = "The scene is shown through the first active primary camera."})
        .validate(
            [](const CameraComponent& camera) -> Result<void>
            {
                if (camera.farPlane <= camera.nearPlane)
                {
                    return makeError(ErrorCode::InvalidArgument, "Camera.farPlane must be larger than nearPlane");
                }
                return {};
            });

    registry
        .addComponent<LightComponent>({.name = "Light",
                                       .displayName = "Light",
                                       .description = "A light at the object's position, shining along its -Z axis.",
                                       .category = "Rendering",
                                       .docLink = std::string(kRenderDocs)})
        .enumProperty("type", "Type", &LightComponent::type,
                      {{"Directional", static_cast<int32_t>(LightType::Directional)},
                       {"Point", static_cast<int32_t>(LightType::Point)},
                       {"Spot", static_cast<int32_t>(LightType::Spot)}})
        .property("color", "Colour", &LightComponent::color, {.minimum = 0.0f, .color = true})
        .property("intensity", "Intensity", &LightComponent::intensity, {.minimum = 0.0f})
        .property("range", "Range", &LightComponent::range,
                  {.tooltip = "In metres (point and spot).", .minimum = 0.001f})
        .property("innerConeAngle", "Inner Cone Angle", &LightComponent::innerConeAngle,
                  {.tooltip = "Half-angle in radians with full brightness (spot).",
                   .minimum = 0.0f,
                   .maximum = kMaxConeAngle})
        .property("outerConeAngle", "Outer Cone Angle", &LightComponent::outerConeAngle,
                  {.tooltip = "Half-angle in radians beyond which there is no light (spot).",
                   .minimum = 0.0f,
                   .maximum = kMaxConeAngle})
        .property("castsShadows", "Casts Shadows", &LightComponent::castsShadows,
                  {.tooltip = "Objects block this light when shadows are on (spot)."})
        .validate(
            [](const LightComponent& light) -> Result<void>
            {
                if (light.innerConeAngle > light.outerConeAngle)
                {
                    return makeError(ErrorCode::InvalidArgument,
                                     "Light.innerConeAngle must not be larger than outerConeAngle");
                }
                return {};
            });
}

void registerEnvironmentTypes(ComponentRegistry& registry)
{
    registry
        .addType<SkySettings>({.name = "Sky",
                               .displayName = "Sky",
                               .description = "The procedural sky and the sunlight it gives.",
                               .category = "Environment",
                               .docLink = std::string(kRenderDocs)})
        .property("sunDirection", "Sun Direction", &SkySettings::sunDirection,
                  {.tooltip = "Points towards the sun; below zero height the sun has set."})
        .property("sunIntensity", "Sun Intensity", &SkySettings::sunIntensity, {.minimum = 0.0f})
        .property("haze", "Haze", &SkySettings::haze, {.tooltip = "0 is perfectly clear air.", .minimum = 0.0f})
        .property("exposure", "Exposure", &SkySettings::exposure, {.minimum = 0.0001f})
        .validate(
            [](const SkySettings& sky) -> Result<void>
            {
                if (glm::length(sky.sunDirection) < 1e-6f)
                {
                    return makeError(ErrorCode::InvalidArgument, "Sky.sunDirection must not be zero");
                }
                return {};
            });

    registry
        .addType<FogSettings>({.name = "Fog",
                               .displayName = "Fog",
                               .description = "Distance fog that fades surfaces into a colour.",
                               .category = "Environment",
                               .docLink = std::string(kRenderDocs)})
        .property("color", "Colour", &FogSettings::color, {.minimum = 0.0f, .color = true})
        .property("start", "Start", &FogSettings::start, {.tooltip = "Where fog begins, in metres.", .minimum = 0.0f})
        .property("end", "End", &FogSettings::end, {.tooltip = "Where surfaces are fully fogged, in metres."})
        .property("skyAmount", "Sky Amount", &FogSettings::skyAmount,
                  {.tooltip = "How much of the sky the fog colour replaces.", .minimum = 0.0f, .maximum = 1.0f})
        .validate(
            [](const FogSettings& fog) -> Result<void>
            {
                if (fog.end <= fog.start)
                {
                    return makeError(ErrorCode::InvalidArgument, "Fog.end must be larger than start");
                }
                return {};
            });
}

} // namespace

void registerSceneTypes(ComponentRegistry& registry)
{
    registerObjectComponents(registry);
    registerRenderComponents(registry);
    registerEnvironmentTypes(registry);
}

} // namespace rm

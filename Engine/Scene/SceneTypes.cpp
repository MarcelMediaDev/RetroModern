// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/SceneTypes.cpp
//  Description: Metadata of the built-in components and the scene environment's settings types.
// =====================================================================================================================

#include "Engine/Scene/AudioComponents.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/InteractionComponents.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/ScriptComponents.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/Scene/WorldComponents.h"

#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>

#include <utility>
#include <vector>

namespace rm
{

namespace
{

constexpr std::string_view kObjectDocs = "Documentation/Developer/Scene.md#what-every-object-has";
constexpr std::string_view kRenderDocs = "Documentation/Developer/Scene.md#drawing-a-scene";
constexpr std::string_view kWorldDocs = "Documentation/Developer/WorldBuilding.md";
constexpr std::string_view kPhysicsDocs = "Documentation/User/Physics/README.md";
constexpr std::string_view kAudioDocs = "Documentation/User/Audio/README.md";
constexpr std::string_view kInteractionDocs = "Documentation/User/Interaction/README.md";
constexpr std::string_view kUiDocs = "Documentation/User/UI/README.md";
constexpr std::string_view kPlayerDocs = "Documentation/User/Player/README.md";
constexpr std::string_view kScriptDocs = "Documentation/User/Scripting/README.md";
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

void registerWorldComponents(ComponentRegistry& registry)
{
    std::vector<EnumOption> kinds;
    for (const geometry::ShapeInfo& info : geometry::shapeKinds())
    {
        kinds.push_back({info.name, static_cast<int32_t>(info.kind)});
    }
    registry
        .addComponent<ShapeComponent>({.name = "Shape",
                                       .displayName = "Shape",
                                       .description = "A solid shape made from a kind and a size.",
                                       .category = "World",
                                       .docLink = std::string(kWorldDocs)})
        .enumProperty("kind", "Kind", &ShapeComponent::kind, std::move(kinds),
                      {.tooltip = "Changing the kind keeps the size."})
        .property("size", "Size", &ShapeComponent::size,
                  {.tooltip = "Width (X), height (Y) and length (Z) in metres. The shape sits on its bottom centre.",
                   .minimum = geometry::kMinShapeSize,
                   .maximum = geometry::kMaxShapeSize})
        .property("steps", "Steps", &ShapeComponent::steps,
                  {.tooltip = "How many steps there are. More steps make each one smaller.",
                   .minimum = 1.0f,
                   .maximum = 64.0f})
        .property("thickness", "Step Thickness", &ShapeComponent::thickness,
                  {.tooltip = "How thick each floating step is, in metres.", .minimum = 0.02f, .maximum = 2.0f})
        .enumProperty("opening", "Opening", &ShapeComponent::opening,
                      {{"None", static_cast<int32_t>(geometry::OpeningKind::None)},
                       {"Door", static_cast<int32_t>(geometry::OpeningKind::Door)},
                       {"Window", static_cast<int32_t>(geometry::OpeningKind::Window)},
                       {"Arch", static_cast<int32_t>(geometry::OpeningKind::Arch)}},
                      {.tooltip = "What is cut into the wall."})
        .property(
            "openingWidth", "Opening Width", &ShapeComponent::openingWidth,
            {.tooltip = "The width of the opening in metres.", .minimum = 0.1f, .maximum = geometry::kMaxShapeSize})
        .property("openingHeight", "Opening Height", &ShapeComponent::openingHeight,
                  {.tooltip = "The height of the top of the opening in metres, the curve of an arch included.",
                   .minimum = 0.1f,
                   .maximum = geometry::kMaxShapeSize})
        .property("openingSill", "Window Height Above Ground", &ShapeComponent::openingSill,
                  {.tooltip = "How high the lower edge of a window is, in metres.",
                   .minimum = 0.0f,
                   .maximum = geometry::kMaxShapeSize})
        .property("angleDegrees", "Turn Angle", &ShapeComponent::angleDegrees,
                  {.tooltip = "How far the ramp turns, in degrees.", .minimum = 10.0f, .maximum = 270.0f})
        .property("laneWidth", "Lane Width", &ShapeComponent::laneWidth,
                  {.tooltip = "How wide the slope is in metres. It stays a little narrower than the ramp's box.",
                   .minimum = geometry::kMinShapeSize,
                   .maximum = geometry::kMaxShapeSize})
        .property("segments", "Sides", &ShapeComponent::segments,
                  {.tooltip = "How many sides round shapes have. More sides look smoother.",
                   .minimum = 3.0f,
                   .maximum = 48.0f})
        .property("detail", "Face Size", &ShapeComponent::detail,
                  {.tooltip = "The size of the faces on the top in metres. Smaller faces can be shaped in more detail.",
                   .minimum = 0.05f,
                   .maximum = geometry::kMaxShapeSize})
        .property("square", "Square", &ShapeComponent::square, {.tooltip = "Make the pillar square instead of round."})
        .property("baseAndCap", "Base and Cap", &ShapeComponent::baseAndCap,
                  {.tooltip = "Add a wider base and cap to the pillar."});

    registry
        .addComponent<EditableMeshComponent>(
            {.name = "EditableMesh",
             .displayName = "Editable Mesh",
             .description = "The shape's faces and corners can be edited. They are saved in a file under Assets/World.",
             .category = "World",
             .docLink = std::string(kWorldDocs)})
        .property("geometry", "Geometry", &EditableMeshComponent::geometry,
                  {.tooltip = "The GUID of the .rmgeo asset that holds this object's mesh."});

    std::vector<EnumOption> profiles;
    for (const geometry::PathProfileInfo& info : geometry::pathProfiles())
    {
        profiles.push_back({info.label, static_cast<int32_t>(info.profile)});
    }
    registry
        .addComponent<PathComponent>(
            {.name = "Path",
             .displayName = "Path",
             .description =
                 "A road, wall, fence or boundary that follows the path's child objects, which are its points.",
             .category = "World",
             .docLink = std::string(kWorldDocs)})
        .enumProperty("profile", "Kind", &PathComponent::profile, std::move(profiles),
                      {.tooltip = "What the path is made into. Changing it keeps the points."})
        .property("width", "Width", &PathComponent::width,
                  {.tooltip = "A road's width or a wall's thickness, in metres.",
                   .minimum = 0.02f,
                   .maximum = geometry::kMaxPathSize})
        .property("height", "Height", &PathComponent::height,
                  {.tooltip = "How tall a wall, fence or boundary is, in metres.",
                   .minimum = 0.05f,
                   .maximum = geometry::kMaxPathSize})
        .property("postSpacing", "Post Spacing", &PathComponent::postSpacing,
                  {.tooltip = "About how far apart a fence's posts are, in metres.", .minimum = 0.2f, .maximum = 20.0f})
        .property("closed", "Closed", &PathComponent::closed,
                  {.tooltip = "Join the last point to the first, for a loop."})
        .property("followGround", "Follow the Ground", &PathComponent::followGround,
                  {.tooltip = "Lie on the terrain and shapes below the path instead of keeping the height of its "
                              "points. Shapes count up to 1 m above the path, so it passes under bridges."});

    registry
        .addComponent<TerrainComponent>({.name = "Terrain",
                                         .displayName = "Terrain",
                                         .description = "Ground that can be raised, lowered, smoothed and painted. Its "
                                                        "heights are saved in a file under Assets/World.",
                                         .category = "World",
                                         .docLink = std::string(kWorldDocs)})
        .property("terrain", "Terrain", &TerrainComponent::terrain,
                  {.tooltip = "The GUID of the .rmterrain asset that holds this object's heights."});

    registry
        .addComponent<SurfaceMaterialsComponent>(
            {.name = "SurfaceMaterials",
             .displayName = "Surface Materials",
             .description = "The materials of a shape's surfaces. Nothing selected uses the default material.",
             .category = "World",
             .docLink = std::string(kWorldDocs)})
        .property("top", "Top", &SurfaceMaterialsComponent::top,
                  {.tooltip = "The upper surface (the slope of a ramp)."})
        .property("sides", "Sides", &SurfaceMaterialsComponent::sides)
        .property("bottom", "Bottom", &SurfaceMaterialsComponent::bottom)
        .property("trim", "Trim", &SurfaceMaterialsComponent::trim,
                  {.tooltip = "Edges and details of shapes that have them."})
        .property("metresPerTextureRepeat", "Texture Size", &SurfaceMaterialsComponent::metresPerTextureRepeat,
                  {.tooltip = "How many metres one repeat of a texture covers.", .minimum = 0.05f, .maximum = 100.0f});
}

void registerPhysicsComponents(ComponentRegistry& registry)
{
    registry
        .addComponent<RigidBodyComponent>({.name = "RigidBody",
                                           .displayName = "Rigid Body",
                                           .description = "Makes the object fall, slide and collide while playing.",
                                           .category = "Physics",
                                           .docLink = std::string(kPhysicsDocs)})
        .enumProperty("motion", "Motion", &RigidBodyComponent::motion,
                      {{"Static", static_cast<int32_t>(BodyMotion::Static)},
                       {"Moving", static_cast<int32_t>(BodyMotion::Moving)},
                       {"Scripted", static_cast<int32_t>(BodyMotion::Scripted)}},
                      {.tooltip = "Static never moves. Moving falls and is pushed around. Scripted follows its "
                                  "Transform and pushes moving objects, but nothing pushes it."})
        .property(
            "mass", "Mass", &RigidBodyComponent::mass,
            {.tooltip = "In kilograms. Heavy objects push light ones away.", .minimum = 0.01f, .maximum = 100000.0f})
        .property("friction", "Friction", &RigidBodyComponent::friction,
                  {.tooltip = "0 slides like ice; 1 grips like rubber.", .minimum = 0.0f, .maximum = 1.0f})
        .property(
            "bounciness", "Bounciness", &RigidBodyComponent::bounciness,
            {.tooltip = "0 stops dead; 1 bounces back to the height it fell from.", .minimum = 0.0f, .maximum = 1.0f});

    registry
        .addComponent<ColliderComponent>(
            {.name = "Collider",
             .displayName = "Collider",
             .description = "The simple solid the object collides as. Shapes and terrain collide without one.",
             .category = "Physics",
             .docLink = std::string(kPhysicsDocs)})
        .enumProperty("shape", "Shape", &ColliderComponent::shape,
                      {{"Box", static_cast<int32_t>(ColliderShape::Box)},
                       {"Sphere", static_cast<int32_t>(ColliderShape::Sphere)},
                       {"Capsule", static_cast<int32_t>(ColliderShape::Capsule)},
                       {"Mesh", static_cast<int32_t>(ColliderShape::Mesh)}},
                      {.tooltip = "A capsule is a cylinder with rounded ends, standing upright."})
        .property("size", "Size", &ColliderComponent::size,
                  {.tooltip = "Width (X), height (Y) and length (Z) of the box in metres.",
                   .minimum = 0.01f,
                   .maximum = 10000.0f})
        .property("radius", "Radius", &ColliderComponent::radius,
                  {.tooltip = "In metres.", .minimum = 0.01f, .maximum = 10000.0f})
        .property("height", "Height", &ColliderComponent::height,
                  {.tooltip = "The capsule's full height in metres, rounded ends included.",
                   .minimum = 0.02f,
                   .maximum = 10000.0f})
        .property("offset", "Centre", &ColliderComponent::offset,
                  {.tooltip = "Where the middle of the collider is, in metres from the object's origin."})
        .property("isTrigger", "Is Trigger", &ColliderComponent::isTrigger,
                  {.tooltip = "Blocks nothing; reports the moving objects that enter and leave it."});

    registry
        .addComponent<CharacterControllerComponent>(
            {.name = "CharacterController",
             .displayName = "Character Controller",
             .description = "An upright capsule that walks, climbs steps and slopes, falls and pushes things while "
                            "playing. Its feet are at the object's origin.",
             .category = "Physics",
             .docLink = std::string(kPhysicsDocs)})
        .property("radius", "Radius", &CharacterControllerComponent::radius,
                  {.tooltip = "Half the width of the capsule, in metres.", .minimum = 0.05f, .maximum = 100.0f})
        .property("height", "Height", &CharacterControllerComponent::height,
                  {.tooltip = "From the feet to the top of the head, in metres.", .minimum = 0.1f, .maximum = 100.0f})
        .property("stepHeight", "Step Height", &CharacterControllerComponent::stepHeight,
                  {.tooltip = "The tallest step it walks up, in metres.", .minimum = 0.0f, .maximum = 10.0f})
        .property("maxSlope", "Max Slope", &CharacterControllerComponent::maxSlope,
                  {.tooltip = "The steepest ground it can stand on, in degrees; steeper ground it slides down.",
                   .minimum = 0.0f,
                   .maximum = 89.0f})
        .property("gravity", "Gravity", &CharacterControllerComponent::gravity,
                  {.tooltip = "How fast it falls, in metres per second squared.", .minimum = 0.0f, .maximum = 1000.0f})
        .property("pushStrength", "Push Strength", &CharacterControllerComponent::pushStrength,
                  {.tooltip = "The most force it pushes moving objects with, in newtons.",
                   .minimum = 0.0f,
                   .maximum = 1000000.0f});
}

void registerAudioComponents(ComponentRegistry& registry)
{
    registry
        .addComponent<AudioSourceComponent>(
            {.name = "AudioSource",
             .displayName = "Audio Source",
             .description = "Plays a sound from the object's position while the game runs.",
             .category = "Audio",
             .docLink = std::string(kAudioDocs)})
        .property("sound", "Sound", &AudioSourceComponent::sound, {.tooltip = "The WAV or OGG sound to play."})
        .property("volume", "Volume", &AudioSourceComponent::volume,
                  {.tooltip = "1 is the sound's own loudness.", .minimum = 0.0f, .maximum = 4.0f})
        .property("pitch", "Pitch", &AudioSourceComponent::pitch,
                  {.tooltip = "2 plays an octave higher and twice as fast; 0.5 an octave lower and half as fast.",
                   .minimum = 0.1f,
                   .maximum = 4.0f})
        .property("loop", "Loop", &AudioSourceComponent::loop, {.tooltip = "Starts again when it ends."})
        .property("playOnStart", "Play On Start", &AudioSourceComponent::playOnStart,
                  {.tooltip = "Starts when the game starts. Otherwise it waits for game code to play it."})
        .property("spatial", "3D Sound", &AudioSourceComponent::spatial,
                  {.tooltip = "Gets quieter with distance and comes from the side the object is on. Off plays the "
                              "same everywhere."})
        .property(
            "minDistance", "Min Distance", &AudioSourceComponent::minDistance,
            {.tooltip = "Full volume up to this far from the camera, in metres.", .minimum = 0.0f, .maximum = 10000.0f})
        .property(
            "maxDistance", "Max Distance", &AudioSourceComponent::maxDistance,
            {.tooltip = "Silent beyond this far from the camera, in metres.", .minimum = 0.0f, .maximum = 10000.0f})
        .enumProperty("bus", "Bus", &AudioSourceComponent::bus,
                      {{"Master", static_cast<int32_t>(AudioBus::Master)},
                       {"Music", static_cast<int32_t>(AudioBus::Music)},
                       {"Effects", static_cast<int32_t>(AudioBus::Effects)},
                       {"Voice", static_cast<int32_t>(AudioBus::Voice)}},
                      {.tooltip = "The volume group it belongs to, so music, effects and voices can be turned up and "
                                  "down separately."});
}

void registerPlayerComponents(ComponentRegistry& registry)
{
    registry
        .addComponent<PlayerControllerComponent>(
            {.name = "PlayerController",
             .displayName = "Player Controller",
             .description = "Makes the object the player: it walks, sprints, jumps and looks around from the keyboard "
                            "and mouse while the game runs. Needs a Character Controller and a Camera below it.",
             .category = "Gameplay",
             .docLink = std::string(kPlayerDocs)})
        .enumProperty("view", "View", &PlayerControllerComponent::view,
                      {{"First Person", static_cast<int32_t>(PlayerView::FirstPerson)},
                       {"Third Person", static_cast<int32_t>(PlayerView::ThirdPerson)}},
                      {.tooltip = "First person looks out of the camera where you placed it, at the player's eyes. "
                                  "Third person puts the camera behind the player."})
        .property("walkSpeed", "Walk Speed", &PlayerControllerComponent::walkSpeed,
                  {.tooltip = "Metres per second.", .minimum = 0.0f, .maximum = 100.0f})
        .property("sprintSpeed", "Sprint Speed", &PlayerControllerComponent::sprintSpeed,
                  {.tooltip = "Metres per second while Shift is held.", .minimum = 0.0f, .maximum = 100.0f})
        .property("jumpHeight", "Jump Height", &PlayerControllerComponent::jumpHeight,
                  {.tooltip = "How high a jump reaches, in metres.", .minimum = 0.0f, .maximum = 100.0f})
        .property("lookSensitivity", "Look Sensitivity", &PlayerControllerComponent::lookSensitivity,
                  {.tooltip = "Degrees turned for every pixel the mouse moves.", .minimum = 0.001f, .maximum = 10.0f})
        .property("minPitch", "Look Down Limit", &PlayerControllerComponent::minPitch,
                  {.tooltip = "How far down the player can look, in degrees (negative looks down).",
                   .minimum = -89.0f,
                   .maximum = 0.0f})
        .property("maxPitch", "Look Up Limit", &PlayerControllerComponent::maxPitch,
                  {.tooltip = "How far up the player can look, in degrees.", .minimum = 0.0f, .maximum = 89.0f})
        .property("cameraDistance", "Camera Distance", &PlayerControllerComponent::cameraDistance,
                  {.tooltip = "Third person: how far behind the player the camera is, in metres. It moves closer "
                              "when a wall is in the way.",
                   .minimum = 0.1f,
                   .maximum = 100.0f})
        .property("cameraHeight", "Camera Height", &PlayerControllerComponent::cameraHeight,
                  {.tooltip = "Third person: the height above the feet the camera turns around, in metres.",
                   .minimum = 0.0f,
                   .maximum = 100.0f});
}

void registerScriptComponents(ComponentRegistry& registry)
{
    registry
        .addComponent<ScriptComponent>(
            {.name = "Script",
             .displayName = "Script",
             .description = "Gives the object behaviour from a Lua script of the project while the game runs.",
             .category = "Scripting",
             .docLink = std::string(kScriptDocs)})
        .property("script", "Script", &ScriptComponent::script,
                  {.tooltip = "The script file, as a path from the project folder."})
        .property("values", "Settings", &ScriptComponent::values,
                  {.tooltip = "The values this object gives the settings the script exposes."});
}

void registerInteractionComponents(ComponentRegistry& registry)
{
    registry
        .addComponent<InteractableComponent>(
            {.name = "Interactable",
             .displayName = "Interactable",
             .description = "Lets the player use the object by looking at it and pressing E while the game runs. The "
                            "object (or one below it) needs a collision, and a script with an onInteract function "
                            "decides what happens.",
             .category = "Gameplay",
             .docLink = std::string(kInteractionDocs)})
        .property("prompt", "Prompt", &InteractableComponent::prompt,
                  {.tooltip = "What pressing E does, shown to the player when they look at the object."})
        .property("maxDistance", "Max Distance", &InteractableComponent::maxDistance,
                  {.tooltip = "How close the player's eyes must be, in metres.", .minimum = 0.1f, .maximum = 10.0f})
        .property("enabled", "Enabled", &InteractableComponent::enabled,
                  {.tooltip = "Off hides the prompt and ignores E, for an object that cannot be used right now."});
}
void registerUiComponents(ComponentRegistry& registry)
{
    registry
        .addComponent<UiCanvasComponent>(
            {.name = "UiCanvas",
             .displayName = "UI Canvas",
             .description = "The root of a game interface. Everything below it that has a UI Rect is drawn over the "
                            "game, in canvas pixels that are scaled to fit the screen.",
             .category = "UI",
             .docLink = std::string(kUiDocs)})
        .enumProperty("scaleMode", "Scale Mode", &UiCanvasComponent::scaleMode,
                      {{"WholePixels", static_cast<int32_t>(UiScaleMode::WholePixels)},
                       {"FitScreen", static_cast<int32_t>(UiScaleMode::FitScreen)}},
                      {.tooltip = "Whole Pixels keeps every canvas pixel square and the same size; Fit Screen "
                                  "stretches exactly to the screen height."})
        .property("referenceHeight", "Reference Height", &UiCanvasComponent::referenceHeight,
                  {.tooltip = "How many canvas pixels tall the screen is; a smaller number makes the interface "
                              "bigger and chunkier.",
                   .minimum = 64.0f,
                   .maximum = 2160.0f})
        .property("sortOrder", "Sort Order", &UiCanvasComponent::sortOrder,
                  {.tooltip = "Canvases with a higher number are drawn over lower ones."})
        .property("interactionPrompt", "Interaction Prompt", &UiCanvasComponent::interactionPrompt,
                  {.tooltip = "Shows what E does for what the player looks at. Turn it off on any canvas to draw "
                              "your own prompt instead."});

    registry
        .addComponent<UiRectComponent>(
            {.name = "UiRect",
             .displayName = "UI Rect",
             .description = "Places and sizes an interface element inside its parent: where it is anchored, which "
                            "point of it sits there, how far it is moved and how big it is.",
             .category = "UI",
             .docLink = std::string(kUiDocs)})
        .property("anchorX", "Anchor X", &UiRectComponent::anchorX,
                  {.tooltip = "Where in the parent the element attaches: 0 is its left edge, 1 its right.",
                   .minimum = 0.0f,
                   .maximum = 1.0f})
        .property("anchorY", "Anchor Y", &UiRectComponent::anchorY,
                  {.tooltip = "0 is the top edge of the parent, 1 the bottom.", .minimum = 0.0f, .maximum = 1.0f})
        .property("pivotX", "Pivot X", &UiRectComponent::pivotX,
                  {.tooltip = "Which point of the element sits at the anchor: 0 is its left edge, 1 its right.",
                   .minimum = 0.0f,
                   .maximum = 1.0f})
        .property("pivotY", "Pivot Y", &UiRectComponent::pivotY,
                  {.tooltip = "0 is the top edge of the element, 1 the bottom.", .minimum = 0.0f, .maximum = 1.0f})
        .property("x", "X", &UiRectComponent::x, {.tooltip = "Canvas pixels to the right of the anchor."})
        .property("y", "Y", &UiRectComponent::y, {.tooltip = "Canvas pixels below the anchor."})
        .property("width", "Width", &UiRectComponent::width, {.tooltip = "Canvas pixels.", .minimum = 0.0f})
        .property("height", "Height", &UiRectComponent::height, {.tooltip = "Canvas pixels.", .minimum = 0.0f})
        .property("stretch", "Stretch", &UiRectComponent::stretch,
                  {.tooltip = "Fills the whole parent; the anchor, pivot, position and size are ignored."});

    registry
        .addComponent<UiPanelComponent>({.name = "UiPanel",
                                         .displayName = "UI Panel",
                                         .description = "A box of one colour on an interface element.",
                                         .category = "UI",
                                         .docLink = std::string(kUiDocs)})
        .property("color", "Colour", &UiPanelComponent::color, {.minimum = 0.0f, .color = true})
        .property("opacity", "Opacity", &UiPanelComponent::opacity,
                  {.tooltip = "0 is invisible, 1 hides what is behind.", .minimum = 0.0f, .maximum = 1.0f});

    registry
        .addComponent<UiImageComponent>({.name = "UiImage",
                                         .displayName = "UI Image",
                                         .description = "A picture on an interface element, scaled to its rectangle.",
                                         .category = "UI",
                                         .docLink = std::string(kUiDocs)})
        .property("texture", "Texture", &UiImageComponent::texture, {.tooltip = "The picture to show."})
        .property("tint", "Tint", &UiImageComponent::tint,
                  {.tooltip = "Multiplied with the picture; white leaves it as it is.", .minimum = 0.0f, .color = true})
        .property("opacity", "Opacity", &UiImageComponent::opacity, {.minimum = 0.0f, .maximum = 1.0f})
        .property("smooth", "Smooth", &UiImageComponent::smooth,
                  {.tooltip = "Blends between pixels when the picture is scaled instead of keeping them square."});

    registry
        .addComponent<UiTextComponent>({.name = "UiText",
                                        .displayName = "UI Text",
                                        .description = "Text on an interface element, placed inside its rectangle.",
                                        .category = "UI",
                                        .docLink = std::string(kUiDocs)})
        .property("text", "Text", &UiTextComponent::text, {.tooltip = "What to write. A line break starts a new line."})
        .property("font", "Font", &UiTextComponent::font,
                  {.tooltip = "A font from the project (.ttf, .otf). Empty uses the built-in pixel font."})
        .property("size", "Size", &UiTextComponent::size,
                  {.tooltip = "Canvas pixels per line. The built-in font draws in multiples of 8.",
                   .minimum = 4.0f,
                   .maximum = 512.0f})
        .property("color", "Colour", &UiTextComponent::color, {.minimum = 0.0f, .color = true})
        .property("opacity", "Opacity", &UiTextComponent::opacity, {.minimum = 0.0f, .maximum = 1.0f})
        .enumProperty("align", "Align", &UiTextComponent::align,
                      {{"Left", static_cast<int32_t>(UiTextAlign::Left)},
                       {"Center", static_cast<int32_t>(UiTextAlign::Center)},
                       {"Right", static_cast<int32_t>(UiTextAlign::Right)}})
        .property("shadow", "Shadow", &UiTextComponent::shadow,
                  {.tooltip = "A dark copy of the text one pixel to the lower right."});

    registry
        .addComponent<UiButtonComponent>(
            {.name = "UiButton",
             .displayName = "UI Button",
             .description = "A box that reacts to the mouse and calls the onClick function of the object's script when "
                            "it is clicked.",
             .category = "UI",
             .docLink = std::string(kUiDocs)})
        .property("color", "Colour", &UiButtonComponent::color, {.minimum = 0.0f, .color = true})
        .property("hoverColor", "Hover Colour", &UiButtonComponent::hoverColor,
                  {.tooltip = "While the mouse is over it.", .minimum = 0.0f, .color = true})
        .property("pressedColor", "Pressed Colour", &UiButtonComponent::pressedColor,
                  {.tooltip = "While the mouse button is held on it.", .minimum = 0.0f, .color = true})
        .property("opacity", "Opacity", &UiButtonComponent::opacity, {.minimum = 0.0f, .maximum = 1.0f})
        .property("interactable", "Interactable", &UiButtonComponent::interactable,
                  {.tooltip = "Off draws it faded and ignores clicks."});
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
    registerWorldComponents(registry);
    registerPhysicsComponents(registry);
    registerAudioComponents(registry);
    registerPlayerComponents(registry);
    registerScriptComponents(registry);
    registerInteractionComponents(registry);
    registerUiComponents(registry);
    registerEnvironmentTypes(registry);
}

} // namespace rm

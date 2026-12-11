// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/ObjectFactory.h
//  Description: The objects the editor's Create menu makes: empty objects, folders, the built-in primitives, lights
//               and cameras, with their menu labels and tooltips.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Geometry/Path.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Scene/GameObject.h"

#include <glm/vec3.hpp>

#include <cstdint>
#include <span>
#include <string_view>

namespace rm
{
class Scene;
namespace geometry
{
class TerrainLibrary;
} // namespace geometry
} // namespace rm

namespace rm::editor
{

struct EditorContext;

enum class ObjectKind : uint8_t
{
    Empty,
    Folder,
    Cube,
    Sphere,
    Cylinder,
    Plane,
    PointLight,
    SpotLight,
    DirectionalLight,
    Camera,
};

struct ObjectKindInfo
{
    ObjectKind kind;
    const char* label;   // menu label and the new object's name
    const char* tooltip; // plain-language explanation for the menu
    bool startsGroup;    // a separator goes before it in menus
};

// Every kind, in menu order.
[[nodiscard]] std::span<const ObjectKindInfo> objectKinds();

// Creates a root object of `kind` named after its label, at `position` (folders have no position). Primitives use
// the built-in mesh and default material; lights and cameras use their component defaults, spot and directional
// lights pointing down.
GameObject createObject(Scene& scene, ObjectKind kind, const glm::vec3& position);

// Creates a root object with a Shape of `kind` at its default size and default surface materials, named after the
// kind's label.
GameObject createShapeObject(Scene& scene, geometry::ShapeKind kind, const glm::vec3& position);

// Creates a root object with a flat terrain of `cells` x `cells` cells `spacing` metres wide, stored in `terrains`
// under a new GUID, centred on `position`. Its four layers start as grass, dirt, rock and sand.
GameObject createTerrainObject(Scene& scene, geometry::TerrainLibrary& terrains, uint32_t cells, float spacing,
                               const glm::vec3& position);

// Creates the starter ground: an 8 by 8 metre grass platform with dirt sides.
GameObject createGroundObject(Scene& scene, const glm::vec3& position);

// Creates a player standing at `position`: a root object with a Character Controller and a first person Player
// Controller, a Camera at its eyes and a plain cylinder for a body, both as its children.
GameObject createPlayerObject(Scene& scene, const glm::vec3& position);

// Creates a root object with a Path of `profile` at its default size, no points yet, and surface materials that suit
// it.
GameObject createPathObject(Scene& scene, geometry::PathProfile profile, const glm::vec3& position);

enum class UiKind : uint8_t
{
    Canvas,
    Panel,
    Text,
    Button,
    Image,
};

struct UiKindInfo
{
    UiKind kind;
    const char* label;   // menu label and the new object's name
    const char* tooltip; // plain-language explanation for the menu
};

// Every kind of interface object, in menu order.
[[nodiscard]] std::span<const UiKindInfo> uiKinds();

// Creates a root object of `kind` named after its label: a canvas, or an element with its UI Rect and the component
// that draws it (a button also gets a Text below it for its label). Elements need a canvas above them; the caller
// parents them.
GameObject createUiObject(Scene& scene, UiKind kind);

// Adds the object `id`, built in `scratch`, to the edited scene with an undoable command named "Create <label>" and
// selects it, as a root or as the last child of `parent` when that is a valid object. It is built in a scratch scene
// and copied in by the command, so undo and redo recreate the same object.
void addObjectFromScratch(EditorContext& editor, Scene& scratch, const Guid& id, std::string_view label,
                          const Guid& parent = {});

} // namespace rm::editor

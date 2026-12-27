// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Serialization/SceneSerializer.cpp
//  Description: rm.scene and rm.prefab JSON writing, reading, validation, prefab differences and format migrations.
// =====================================================================================================================

#include "Engine/Serialization/SceneSerializer.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/PrefabLibrary.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Serialization/JsonDocument.h"

#include <array>
#include <charconv>
#include <cstdlib>
#include <format>
#include <limits>
#include <optional>
#include <span>
#include <vector>

namespace rm
{

namespace
{

using detail::documentToText;
using detail::FileFormat;
using detail::Json;
using detail::Migration;
using detail::parseDocument;

// Version 2 added the optional "folder" flag on objects; without it an object is not a folder, so version 1 data
// is already valid version 2 data.
void migrateSceneVersion1To2(Json& /*data*/)
{
}

// Version 3 added the optional "prefab" field on objects; without it an object is not a prefab instance.
void migrateSceneVersion2To3(Json& /*data*/)
{
}

// Scene version 4 and prefab version 2 made a curved ramp fill its size box. Before, its turn was a circle: size X was
// the lane's width, size Z was unused and "innerRadius" set the bend; now size X and Z are the box the turn fills and
// "laneWidth" is the lane's width. An object of a prefab instance that stores only some Shape values cannot be told
// apart from other shapes and is left as it is.
void convertCurvedRamps(Json& data)
{
    const auto objects = data.find("objects");
    if (objects == data.end() || !objects->is_array())
    {
        return;
    }
    for (Json& entry : *objects)
    {
        if (!entry.is_object() || !entry.contains("components") || !entry["components"].is_object())
        {
            continue;
        }
        Json& components = entry["components"];
        const auto shape = components.find("Shape");
        if (shape == components.end() || !shape->is_object())
        {
            continue;
        }
        const auto kind = shape->find("kind");
        const auto size = shape->find("size");
        const auto radius = shape->find("innerRadius");
        const auto angle = shape->find("angleDegrees");
        if (kind == shape->end() || *kind != "CurvedRamp" || size == shape->end() || !size->is_array() ||
            size->size() != 3 || !(*size)[0].is_number() || radius == shape->end() || !radius->is_number())
        {
            continue;
        }
        const float lane = (*size)[0].get<float>();
        const float angleDegrees = angle != shape->end() && angle->is_number() ? angle->get<float>() : 90.0f;
        const glm::vec2 footprint =
            geometry::circularCurvedRampFootprint(angleDegrees, radius->get<float>() + lane, lane);
        (*size)[0] = footprint.x;
        (*size)[2] = footprint.y;
        (*shape)["laneWidth"] = lane;
        shape->erase("innerRadius");
    }
}

// The absent preset in version 4 already means "inherit".
void migrateSceneVersion4To5(Json& /*data*/)
{
}

constexpr std::array<Migration, kSceneFormatVersion - 1> kSceneMigrations{
    &migrateSceneVersion1To2, &migrateSceneVersion2To3, &convertCurvedRamps, &migrateSceneVersion4To5};
constexpr std::array<Migration, kPrefabFormatVersion - 1> kPrefabMigrations{&convertCurvedRamps};

constexpr FileFormat kSceneFile{kSceneFormat, kSceneFormatVersion, kSceneMigrations};
constexpr FileFormat kPrefabFile{kPrefabFormat, kPrefabFormatVersion, kPrefabMigrations};

// The object in a loaded prefab that a prefab instance object copies, or an invalid GameObject.
GameObject findPrefabSource(const PrefabLibrary* prefabs, const Guid& prefabId, const Guid& sourceId)
{
    const Scene* content = prefabs != nullptr ? prefabs->find(prefabId) : nullptr;
    // GameObject is a mutable handle; the prefab is only read.
    return content != nullptr ? const_cast<Scene*>(content)->findByGuid(sourceId) : GameObject();
}

// ---------------------------------------------------------------------------------------------------------------------
// Writing
// ---------------------------------------------------------------------------------------------------------------------

// The shortest decimal text that reads back as the same float, so files stay readable ("0.1", not
// "0.10000000149011612").
Json floatToJson(float value)
{
    std::array<char, 32> text{};
    [[maybe_unused]] const auto [end, error] = std::to_chars(text.data(), text.data() + text.size(), value);
    RM_ASSERT(error == std::errc(), "Float formatting failed");
    *end = '\0';
    return Json(std::strtod(text.data(), nullptr));
}

Json vec3ToJson(const glm::vec3& value)
{
    return Json::array({floatToJson(value.x), floatToJson(value.y), floatToJson(value.z)});
}

Json valueToJson(const PropertyInfo& property, const PropertyValue& value)
{
    switch (property.type)
    {
    case PropertyType::Bool:
        return Json(std::get<bool>(value));
    case PropertyType::Int:
        return Json(std::get<int32_t>(value));
    case PropertyType::Float:
        return floatToJson(std::get<float>(value));
    case PropertyType::Vec3:
    case PropertyType::Color:
        return vec3ToJson(std::get<glm::vec3>(value));
    case PropertyType::Quat:
    {
        const glm::quat& rotation = std::get<glm::quat>(value);
        return Json::array(
            {floatToJson(rotation.x), floatToJson(rotation.y), floatToJson(rotation.z), floatToJson(rotation.w)});
    }
    case PropertyType::String:
        return Json(std::get<std::string>(value));
    case PropertyType::Guid:
        return Json(std::get<Guid>(value).toString());
    case PropertyType::Table:
    {
        Json table = Json::object();
        for (const auto& [name, entry] : std::get<ValueTable>(value))
        {
            table[name] = std::visit([](const auto& item) { return Json(item); }, entry);
        }
        return table;
    }
    case PropertyType::Enum:
    {
        const EnumOption* option = property.findEnumOption(std::get<int32_t>(value));
        RM_ASSERT(option != nullptr, "Enum value without a name");
        return option != nullptr ? Json(option->name) : Json(std::get<int32_t>(value));
    }
    }
    return Json();
}

Json typeToJson(const TypeInfo& type, const void* object)
{
    Json result = Json::object();
    for (const PropertyInfo& property : type.properties)
    {
        if (property.serialized)
        {
            result[property.name] = valueToJson(property, property.get(object));
        }
    }
    return result;
}

Json environmentToJson(const SceneEnvironment& environment, const ComponentRegistry& registry)
{
    const TypeInfo* sky = registry.findType<SkySettings>();
    const TypeInfo* fog = registry.findType<FogSettings>();
    RM_ASSERT(sky != nullptr && fog != nullptr, "Scene types are not registered");
    Json result = Json::object();
    result["sky"] = environment.sky ? typeToJson(*sky, &*environment.sky) : Json();
    result["fog"] = environment.fog ? typeToJson(*fog, &*environment.fog) : Json();
    if (!environment.renderPreset.empty())
    {
        result["renderPreset"] = environment.renderPreset;
    }
    return result;
}

// The serialized properties whose values differ between the two structs.
Json differencesToJson(const TypeInfo& type, const void* object, const void* source)
{
    Json result = Json::object();
    for (const PropertyInfo& property : type.properties)
    {
        if (property.serialized)
        {
            const PropertyValue value = property.get(object);
            if (value != property.get(source))
            {
                result[property.name] = valueToJson(property, value);
            }
        }
    }
    return result;
}

Json objectToJson(const GameObject& object, const ComponentRegistry& registry, const PrefabLibrary* prefabs)
{
    Json result = Json::object();
    result["id"] = object.guid().toString();
    const GameObject parent = object.parent();
    result["parent"] = parent.isValid() ? Json(parent.guid().toString()) : Json();

    GameObject source;
    if (const auto* instance = object.tryGetComponent<PrefabInstanceComponent>())
    {
        result["prefab"] = Json::object({{"id", instance->prefab.toString()}, {"source", instance->source.toString()}});
        source = findPrefabSource(prefabs, instance->prefab, instance->source);
        if (!source.isValid())
        {
            RM_LOG_WARN("Serialization",
                        "Object '{}' of prefab {} is saved with all its properties: the prefab is not "
                        "loaded or has no object {}",
                        object.name(), instance->prefab.toString(), instance->source.toString());
        }
    }
    else if (object.isFolder())
    {
        result["folder"] = true;
    }

    Json components = Json::object();
    for (const ComponentInfo* component : registry.components())
    {
        if (!component->has(object))
        {
            continue;
        }
        if (source.isValid() && component->has(source))
        {
            Json differences =
                differencesToJson(component->type, component->getConst(object), component->getConst(source));
            if (!differences.empty())
            {
                components[component->type.name] = std::move(differences);
            }
        }
        else
        {
            components[component->type.name] = typeToJson(component->type, component->getConst(object));
        }
    }
    // A prefab instance gets its unknown components from the prefab.
    const auto* unknown = object.tryGetComponent<UnknownComponentsComponent>();
    if (unknown != nullptr && !source.isValid())
    {
        for (const UnknownComponentsComponent::Entry& entry : unknown->components)
        {
            components[entry.name] = Json::parse(entry.json);
        }
    }
    result["components"] = std::move(components);
    return result;
}

void appendObjects(const GameObject& object, const ComponentRegistry& registry, const PrefabLibrary* prefabs,
                   Json& objects)
{
    objects.push_back(objectToJson(object, registry, prefabs));
    for (const GameObject& child : object.children())
    {
        appendObjects(child, registry, prefabs, objects);
    }
}

Json objectsToJson(const Scene& scene, const ComponentRegistry& registry, const PrefabLibrary* prefabs)
{
    // GameObject is a mutable handle; it is only used for reading here.
    Scene& readable = const_cast<Scene&>(scene);
    Json objects = Json::array();
    for (const Guid& root : scene.rootObjects())
    {
        appendObjects(readable.findByGuid(root), registry, prefabs, objects);
    }
    return objects;
}

// ---------------------------------------------------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------------------------------------------------

// What a file may contain: scenes have an environment and prefab instances, prefabs have neither, and object lists
// (serializeObjects) have prefab instances and roots whose parents are already in the scene they are added to.
enum class FileKind : uint8_t
{
    Scene,
    Prefab,
    Objects,
};

class Reader
{
public:
    // `outerScene`: for object lists read into a scratch scene, the scene they will be added to, where parents not in
    // the list are looked up (the objects stay roots in the scratch scene).
    Reader(std::string_view sourceName, const ComponentRegistry& registry, FileKind kind, const PrefabLibrary* prefabs,
           bool reportWarnings, Scene* outerScene = nullptr)
        : m_sourceName(sourceName)
        , m_registry(registry)
        , m_kind(kind)
        , m_prefabs(prefabs)
        , m_reportWarnings(reportWarnings)
        , m_outerScene(outerScene)
    {
    }

    Result<void> read(const Json& data, Scene& scene)
    {
        if (!data.is_object())
        {
            return fail("/data", "must be an object");
        }
        switch (m_kind)
        {
        case FileKind::Scene:
            if (Result<void> environment = readEnvironment(data, scene); !environment)
            {
                return environment;
            }
            break;
        case FileKind::Prefab:
            if (data.contains("environment"))
            {
                warn("/data/environment", "prefabs have no environment, ignored");
            }
            break;
        case FileKind::Objects:
            if (data.contains("environment"))
            {
                warn("/data/environment", "object lists have no environment, ignored");
            }
            break;
        }
        const auto objects = data.find("objects");
        if (objects == data.end() || !objects->is_array())
        {
            return fail("/data/objects", "must be an array");
        }
        for (std::size_t index = 0; index < objects->size(); ++index)
        {
            if (Result<void> object = readObject((*objects)[index], std::format("/data/objects/{}", index), scene);
                !object)
            {
                return object;
            }
        }
        if (m_kind == FileKind::Prefab && scene.rootObjects().size() != 1)
        {
            return fail("/data/objects", "a prefab must have exactly one root object");
        }
        return {};
    }

private:
    [[nodiscard]] std::unexpected<Error> fail(std::string_view pointer, std::string_view problem) const
    {
        return makeError(ErrorCode::ParseError, "{}: {}: {}", m_sourceName, pointer, problem);
    }

    void warn(std::string_view pointer, std::string_view problem) const
    {
        if (m_reportWarnings)
        {
            RM_LOG_WARN("Serialization", "{}: {}: {}", m_sourceName, pointer, problem);
        }
    }

    Result<void> readEnvironment(const Json& data, Scene& scene) const
    {
        SceneEnvironment& environment = scene.environment();
        const auto found = data.find("environment");
        if (found == data.end())
        {
            return {};
        }
        if (!found->is_object())
        {
            return fail("/data/environment", "must be an object");
        }
        if (Result<void> sky = readOptional(*found, "sky", environment.sky); !sky)
        {
            return sky;
        }
        if (Result<void> fog = readOptional(*found, "fog", environment.fog); !fog)
        {
            return fog;
        }
        if (const auto preset = found->find("renderPreset"); preset != found->end())
        {
            if (!preset->is_string())
            {
                return fail("/data/environment/renderPreset", "must be a preset name");
            }
            environment.renderPreset = preset->get<std::string>();
            if (!environment.renderPreset.empty() && !findRenderPreset(environment.renderPreset))
            {
                warn("/data/environment/renderPreset", "unknown preset, keeping its name and using host settings");
            }
        }
        for (const auto& [key, value] : found->items())
        {
            if (key != "sky" && key != "fog" && key != "renderPreset")
            {
                warn("/data/environment/" + key, "unknown field, ignored");
            }
        }
        return {};
    }

    template <typename T>
    Result<void> readOptional(const Json& environment, std::string_view key, std::optional<T>& settings) const
    {
        const auto found = environment.find(std::string(key));
        if (found == environment.end())
        {
            return {};
        }
        if (found->is_null())
        {
            settings.reset();
            return {};
        }
        const TypeInfo* type = m_registry.findType<T>();
        RM_ASSERT(type != nullptr, "Scene types are not registered");
        T value{};
        if (Result<void> read = readType(*type, &value, *found, std::format("/data/environment/{}", key)); !read)
        {
            return read;
        }
        settings = value;
        return {};
    }

    struct PrefabReference
    {
        Guid prefabId;
        GameObject source; // invalid when the object is not a prefab instance
    };

    Result<PrefabReference> readPrefabReference(const Json& entry, const std::string& pointer) const
    {
        const auto found = entry.find("prefab");
        if (found == entry.end())
        {
            return PrefabReference{};
        }
        const std::string prefabPointer = pointer + "/prefab";
        switch (m_kind)
        {
        case FileKind::Scene:
        case FileKind::Objects:
            break;
        case FileKind::Prefab:
            return fail(prefabPointer, "prefabs cannot contain prefab instances");
        }
        const auto readGuid = [&found](const char* key) -> Result<Guid>
        {
            const auto text = found->find(key);
            if (text == found->end() || !text->is_string())
            {
                return makeError(ErrorCode::ParseError, "missing");
            }
            return Guid::parse(text->get<std::string>());
        };
        const Result<Guid> prefabId = found->is_object() ? readGuid("id") : Result<Guid>(Guid());
        const Result<Guid> sourceId = found->is_object() ? readGuid("source") : Result<Guid>(Guid());
        if (!prefabId || !sourceId || !prefabId->isValid() || !sourceId->isValid())
        {
            return fail(prefabPointer, "must be an object with \"id\" and \"source\" GUID strings");
        }
        if (m_prefabs == nullptr || m_prefabs->find(*prefabId) == nullptr)
        {
            return fail(prefabPointer + "/id", std::format("prefab {} is not loaded", prefabId->toString()));
        }
        const GameObject source = findPrefabSource(m_prefabs, *prefabId, *sourceId);
        if (!source.isValid())
        {
            return fail(prefabPointer + "/source",
                        std::format("prefab {} has no object {}", prefabId->toString(), sourceId->toString()));
        }
        return PrefabReference{*prefabId, source};
    }

    Result<void> readObject(const Json& entry, const std::string& pointer, Scene& scene) const
    {
        if (!entry.is_object())
        {
            return fail(pointer, "must be an object");
        }
        const auto idText = entry.find("id");
        if (idText == entry.end() || !idText->is_string())
        {
            return fail(pointer + "/id", "must be a GUID string");
        }
        const Result<Guid> id = Guid::parse(idText->get<std::string>());
        if (!id)
        {
            return fail(pointer + "/id", id.error().message);
        }

        GameObject parent;
        // The parent the folder rule is checked against; for an object list read into a scratch scene it may be in
        // the outer scene while `parent` stays invalid.
        GameObject ruleParent;
        if (const auto parentText = entry.find("parent"); parentText != entry.end() && !parentText->is_null())
        {
            const Result<Guid> parentId =
                parentText->is_string() ? Guid::parse(parentText->get<std::string>()) : Result<Guid>(Guid());
            if (!parentId || !parentId->isValid())
            {
                return fail(pointer + "/parent", "must be null or a GUID string");
            }
            parent = scene.findByGuid(*parentId);
            ruleParent = parent;
            if (!parent.isValid() && m_kind == FileKind::Objects && m_outerScene != nullptr)
            {
                ruleParent = m_outerScene->findByGuid(*parentId);
            }
            if (!ruleParent.isValid())
            {
                return fail(pointer + "/parent", m_kind == FileKind::Objects
                                                     ? "refers to an object that is neither in the scene nor earlier "
                                                       "in the list"
                                                     : "refers to an object that does not come earlier in the file");
            }
        }

        const Result<PrefabReference> prefab = readPrefabReference(entry, pointer);
        if (!prefab)
        {
            return std::unexpected(prefab.error());
        }
        const bool instance = prefab->source.isValid();

        bool folder = instance && prefab->source.isFolder();
        if (const auto folderFlag = entry.find("folder"); folderFlag != entry.end())
        {
            if (instance)
            {
                return fail(pointer + "/folder", "comes from the prefab and must not be given for a prefab instance");
            }
            if (!folderFlag->is_boolean())
            {
                return fail(pointer + "/folder", "must be true or false");
            }
            folder = folderFlag->get<bool>();
        }
        if (folder && ruleParent.isValid() && !ruleParent.isFolder())
        {
            return fail(pointer + "/parent", "a folder can only be inside another folder");
        }

        Result<GameObject> object =
            instance ? createPrefabInstanceObject(scene, *id, prefab->prefabId, prefab->source, m_registry)
            : folder ? scene.createFolderWithId(*id, "")
                     : scene.createGameObjectWithId(*id, "");
        if (!object)
        {
            return fail(pointer + "/id", object.error().message);
        }
        if (parent.isValid())
        {
            object->setParent(parent, false);
        }

        const auto components = entry.find("components");
        if (components == entry.end())
        {
            return {};
        }
        if (!components->is_object())
        {
            return fail(pointer + "/components", "must be an object");
        }
        const ComponentInfo* metadata = m_registry.findComponent<MetadataComponent>();
        for (const auto& [name, value] : components->items())
        {
            const std::string componentPointer = pointer + "/components/" + name;
            const ComponentInfo* component = m_registry.findComponent(name);
            if (instance)
            {
                if (component == nullptr || !component->has(*object))
                {
                    return fail(componentPointer,
                                "is not on the prefab's object; prefab instances cannot add components");
                }
            }
            else if (folder && component != metadata)
            {
                return fail(componentPointer, "folders have no components other than Metadata");
            }
            if (component == nullptr)
            {
                warn(componentPointer, "unknown component, kept unchanged for saving");
                auto* unknown = object->tryGetComponent<UnknownComponentsComponent>();
                if (unknown == nullptr)
                {
                    unknown = &object->addComponent<UnknownComponentsComponent>();
                }
                unknown->components.push_back({name, value.dump()});
                continue;
            }
            if (!component->has(*object))
            {
                component->add(*object);
            }
            if (Result<void> read = readType(component->type, component->get(*object), value, componentPointer); !read)
            {
                return read;
            }
        }
        return {};
    }

    Result<void> readType(const TypeInfo& type, void* object, const Json& value, const std::string& pointer) const
    {
        if (!value.is_object())
        {
            return fail(pointer, "must be an object");
        }
        for (const auto& [key, field] : value.items())
        {
            const PropertyInfo* property = type.findProperty(key);
            if (property == nullptr || !property->serialized)
            {
                warn(pointer + "/" + key, "unknown field, ignored");
                continue;
            }
            Result<PropertyValue> parsed = readValue(*property, field, pointer + "/" + key);
            if (!parsed)
            {
                return std::unexpected(parsed.error());
            }
            property->set(object, *parsed);
        }
        if (Result<void> checked = type.check(object); !checked)
        {
            return fail(pointer, checked.error().message);
        }
        return {};
    }

    Result<PropertyValue> readValue(const PropertyInfo& property, const Json& value, const std::string& pointer) const
    {
        switch (property.type)
        {
        case PropertyType::Bool:
            if (!value.is_boolean())
            {
                return fail(pointer, "must be true or false");
            }
            return PropertyValue(value.get<bool>());
        case PropertyType::Int:
            if (!value.is_number_integer() || value.get<int64_t>() < std::numeric_limits<int32_t>::min() ||
                value.get<int64_t>() > std::numeric_limits<int32_t>::max())
            {
                return fail(pointer, "must be a whole number");
            }
            return PropertyValue(static_cast<int32_t>(value.get<int64_t>()));
        case PropertyType::Float:
            if (!value.is_number())
            {
                return fail(pointer, "must be a number");
            }
            return PropertyValue(static_cast<float>(value.get<double>()));
        case PropertyType::Vec3:
        case PropertyType::Color:
        {
            const std::optional<std::array<float, 4>> numbers = readNumbers(value, 3);
            if (!numbers)
            {
                return fail(pointer, "must be an array of 3 numbers");
            }
            return PropertyValue(glm::vec3((*numbers)[0], (*numbers)[1], (*numbers)[2]));
        }
        case PropertyType::Quat:
        {
            const std::optional<std::array<float, 4>> numbers = readNumbers(value, 4);
            if (!numbers)
            {
                return fail(pointer, "must be an array of 4 numbers (x, y, z, w)");
            }
            return PropertyValue(glm::quat((*numbers)[3], (*numbers)[0], (*numbers)[1], (*numbers)[2]));
        }
        case PropertyType::String:
            if (!value.is_string())
            {
                return fail(pointer, "must be a string");
            }
            return PropertyValue(value.get<std::string>());
        case PropertyType::Guid:
        {
            const Result<Guid> id = value.is_string() ? Guid::parse(value.get<std::string>()) : Result<Guid>();
            if (!value.is_string() || !id)
            {
                return fail(pointer, "must be a GUID string of 32 hex digits");
            }
            return PropertyValue(*id);
        }
        case PropertyType::Table:
        {
            if (!value.is_object())
            {
                return fail(pointer, "must be an object of named values");
            }
            ValueTable table;
            for (const auto& [name, entry] : value.items())
            {
                if (entry.is_boolean())
                {
                    table.emplace(name, entry.get<bool>());
                }
                else if (entry.is_number())
                {
                    table.emplace(name, entry.get<double>());
                }
                else if (entry.is_string())
                {
                    table.emplace(name, entry.get<std::string>());
                }
                else
                {
                    return fail(pointer + "/" + name, "must be true or false, a number or a string");
                }
            }
            return PropertyValue(std::move(table));
        }
        case PropertyType::Enum:
        {
            const EnumOption* option = value.is_string() ? property.findEnumOption(value.get<std::string>()) : nullptr;
            if (option == nullptr)
            {
                std::string names;
                for (const EnumOption& candidate : property.enumOptions)
                {
                    names += (names.empty() ? "" : ", ") + candidate.name;
                }
                return fail(pointer, std::format("must be one of: {}", names));
            }
            return PropertyValue(option->value);
        }
        }
        return fail(pointer, "has an unsupported type");
    }

    static std::optional<std::array<float, 4>> readNumbers(const Json& value, std::size_t count)
    {
        if (!value.is_array() || value.size() != count)
        {
            return std::nullopt;
        }
        std::array<float, 4> numbers{};
        for (std::size_t index = 0; index < count; ++index)
        {
            if (!value[index].is_number())
            {
                return std::nullopt;
            }
            numbers[index] = static_cast<float>(value[index].get<double>());
        }
        return numbers;
    }

    std::string_view m_sourceName;
    const ComponentRegistry& m_registry;
    FileKind m_kind;
    const PrefabLibrary* m_prefabs;
    bool m_reportWarnings;
    Scene* m_outerScene;
};

Result<void> readDocument(std::string_view text, std::string_view sourceName, const ComponentRegistry& registry,
                          Scene& scene, FileKind kind, const PrefabLibrary* prefabs)
{
    const Result<Json> document = parseDocument(text, sourceName, kind == FileKind::Prefab ? kPrefabFile : kSceneFile);
    if (!document)
    {
        return std::unexpected(document.error());
    }
    const Json& data = (*document)["data"];

    // Load into a scratch scene first, so a file that fails half-way leaves `scene` untouched.
    Scene scratch;
    if (Result<void> checked = Reader(sourceName, registry, kind, prefabs, false).read(data, scratch); !checked)
    {
        return checked;
    }
    scene.clear();
    const Result<void> loaded = Reader(sourceName, registry, kind, prefabs, true).read(data, scene);
    RM_ASSERT(loaded.has_value(), "A file that loaded once failed to load again");
    return loaded;
}

} // namespace

std::string serializeScene(const Scene& scene, const ComponentRegistry& registry, const PrefabLibrary* prefabs)
{
    Json data = Json::object();
    data["environment"] = environmentToJson(scene.environment(), registry);
    data["objects"] = objectsToJson(scene, registry, prefabs);
    return documentToText(kSceneFile, std::move(data));
}

Result<void> deserializeScene(std::string_view text, std::string_view sourceName, const ComponentRegistry& registry,
                              Scene& scene, const PrefabLibrary* prefabs)
{
    return readDocument(text, sourceName, registry, scene, FileKind::Scene, prefabs);
}

Result<void> saveScene(const std::filesystem::path& path, const Scene& scene, const ComponentRegistry& registry,
                       const PrefabLibrary* prefabs)
{
    return writeTextFileAtomically(path, serializeScene(scene, registry, prefabs));
}

Result<void> loadScene(const std::filesystem::path& path, const ComponentRegistry& registry, Scene& scene,
                       const PrefabLibrary* prefabs)
{
    const Result<std::string> text = readTextFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return deserializeScene(*text, path.string(), registry, scene, prefabs);
}

std::string serializeObjects(const Scene& scene, std::span<const Guid> roots, const ComponentRegistry& registry,
                             const PrefabLibrary* prefabs)
{
    Scene& readable = const_cast<Scene&>(scene);
    Json objects = Json::array();
    for (const Guid& root : roots)
    {
        const GameObject object = readable.findByGuid(root);
        RM_ASSERT(object.isValid(), "serializeObjects() needs objects of the scene");
        if (object.isValid())
        {
            appendObjects(object, registry, prefabs, objects);
        }
    }
    Json data = Json::object();
    data["objects"] = std::move(objects);
    return documentToText(kSceneFile, std::move(data));
}

Result<std::vector<Guid>> deserializeObjects(std::string_view text, std::string_view sourceName,
                                             const ComponentRegistry& registry, Scene& scene,
                                             const PrefabLibrary* prefabs)
{
    const Result<Json> document = parseDocument(text, sourceName, kSceneFile);
    if (!document)
    {
        return std::unexpected(document.error());
    }
    const Json& data = (*document)["data"];

    // Check the list in a scratch scene first (parents outside it are looked up in `scene`), and that none of its
    // GUIDs is taken, so a list that fails leaves `scene` untouched.
    Scene scratch;
    if (Result<void> checked =
            Reader(sourceName, registry, FileKind::Objects, prefabs, false, &scene).read(data, scratch);
        !checked)
    {
        return std::unexpected(checked.error());
    }
    const auto ids = scratch.registry().view<IdComponent>();
    for (const entt::entity entity : ids)
    {
        const Guid& id = ids.get<IdComponent>(entity).id;
        if (scene.findByGuid(id).isValid())
        {
            return makeError(ErrorCode::InvalidArgument, "{}: object {} is already in the scene", sourceName,
                             id.toString());
        }
    }
    const std::vector<Guid> roots(scratch.rootObjects().begin(), scratch.rootObjects().end());
    const Result<void> added = Reader(sourceName, registry, FileKind::Objects, prefabs, true).read(data, scene);
    RM_ASSERT(added.has_value(), "An object list that loaded once failed to load again");
    if (!added)
    {
        return std::unexpected(added.error());
    }
    return roots;
}

std::string serializePrefab(const Scene& content, const ComponentRegistry& registry)
{
    RM_ASSERT(content.rootObjects().size() == 1, "A prefab must have exactly one root object");
    Json data = Json::object();
    data["objects"] = objectsToJson(content, registry, nullptr);
    return documentToText(kPrefabFile, std::move(data));
}

Result<void> deserializePrefab(std::string_view text, std::string_view sourceName, const ComponentRegistry& registry,
                               Scene& content)
{
    return readDocument(text, sourceName, registry, content, FileKind::Prefab, nullptr);
}

Result<void> savePrefab(const std::filesystem::path& path, const Scene& content, const ComponentRegistry& registry)
{
    return writeTextFileAtomically(path, serializePrefab(content, registry));
}

Result<void> loadPrefab(const std::filesystem::path& path, const ComponentRegistry& registry, Scene& content)
{
    const Result<std::string> text = readTextFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return deserializePrefab(*text, path.string(), registry, content);
}

#if defined(RM_ENABLE_ASSERTS)
detail::Json inspectLiveComponents(const GameObject& object, const ComponentRegistry& registry)
{
    detail::Json result = detail::Json::object();
    for (const auto* component : registry.components())
    {
        if (component->has(object))
        {
            result[component->type.name] = typeToJson(component->type, component->getConst(object));
        }
    }
    return result;
}
#endif
} // namespace rm

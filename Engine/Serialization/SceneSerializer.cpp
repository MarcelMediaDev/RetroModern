// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Serialization/SceneSerializer.cpp
//  Description: rm.scene JSON writing, reading, validation and format migrations.
// =====================================================================================================================

#include "Engine/Serialization/SceneSerializer.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"

#include <nlohmann/json.hpp>

#include <array>
#include <charconv>
#include <cstdlib>
#include <format>
#include <limits>
#include <optional>
#include <vector>

namespace rm
{

namespace
{

using Json = nlohmann::ordered_json;

// kSceneMigrations[n] upgrades the "data" of version n + 1 to version n + 2. Never change a migration once it has
// been released; add a new one and a fixture file for it instead.
using Migration = void (*)(Json& data);

// Version 2 added the optional "folder" flag on objects; without it an object is not a folder, so version 1 data
// is already valid version 2 data.
void migrateVersion1To2(Json& /*data*/)
{
}

constexpr std::array<Migration, kSceneFormatVersion - 1> kSceneMigrations{&migrateVersion1To2};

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
    return result;
}

Json objectToJson(const GameObject& object, const ComponentRegistry& registry)
{
    Json result = Json::object();
    result["id"] = object.guid().toString();
    const GameObject parent = object.parent();
    result["parent"] = parent.isValid() ? Json(parent.guid().toString()) : Json();
    if (object.isFolder())
    {
        result["folder"] = true;
    }
    Json components = Json::object();
    for (const ComponentInfo* component : registry.components())
    {
        if (component->has(object))
        {
            components[component->type.name] = typeToJson(component->type, component->getConst(object));
        }
    }
    if (const auto* unknown = object.tryGetComponent<UnknownComponentsComponent>())
    {
        for (const UnknownComponentsComponent::Entry& entry : unknown->components)
        {
            components[entry.name] = Json::parse(entry.json);
        }
    }
    result["components"] = std::move(components);
    return result;
}

void appendObjects(const GameObject& object, const ComponentRegistry& registry, Json& objects)
{
    objects.push_back(objectToJson(object, registry));
    for (const GameObject& child : object.children())
    {
        appendObjects(child, registry, objects);
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------------------------------------------------

class Reader
{
public:
    Reader(std::string_view sourceName, const ComponentRegistry& registry, bool reportWarnings)
        : m_sourceName(sourceName)
        , m_registry(registry)
        , m_reportWarnings(reportWarnings)
    {
    }

    Result<void> read(const Json& data, Scene& scene)
    {
        if (!data.is_object())
        {
            return fail("/data", "must be an object");
        }
        if (Result<void> environment = readEnvironment(data, scene); !environment)
        {
            return environment;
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
        for (const auto& [key, value] : found->items())
        {
            if (key != "sky" && key != "fog")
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
        if (const auto parentText = entry.find("parent"); parentText != entry.end() && !parentText->is_null())
        {
            const Result<Guid> parentId =
                parentText->is_string() ? Guid::parse(parentText->get<std::string>()) : Result<Guid>(Guid());
            if (!parentId || !parentId->isValid())
            {
                return fail(pointer + "/parent", "must be null or a GUID string");
            }
            parent = scene.findByGuid(*parentId);
            if (!parent.isValid())
            {
                return fail(pointer + "/parent", "refers to an object that does not come earlier in the file");
            }
        }

        bool folder = false;
        if (const auto folderFlag = entry.find("folder"); folderFlag != entry.end())
        {
            if (!folderFlag->is_boolean())
            {
                return fail(pointer + "/folder", "must be true or false");
            }
            folder = folderFlag->get<bool>();
        }
        if (folder && parent.isValid() && !parent.isFolder())
        {
            return fail(pointer + "/parent", "a folder can only be inside another folder");
        }

        Result<GameObject> object = folder ? scene.createFolderWithId(*id, "") : scene.createGameObjectWithId(*id, "");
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
            if (folder && component != metadata)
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
    bool m_reportWarnings;
};

Result<Json> parseDocument(std::string_view text, std::string_view sourceName)
{
    Json document;
    try
    {
        document = Json::parse(text);
    }
    catch (const Json::parse_error& error)
    {
        return makeError(ErrorCode::ParseError, "{}: invalid JSON at byte {}: {}", sourceName, error.byte,
                         error.what());
    }
    if (!document.is_object())
    {
        return makeError(ErrorCode::ParseError, "{}: /: must be an object", sourceName);
    }
    const auto format = document.find("format");
    if (format == document.end() || !format->is_string() || format->get<std::string>() != kSceneFormat)
    {
        return makeError(ErrorCode::ParseError, "{}: /format: must be \"{}\"", sourceName, kSceneFormat);
    }
    const auto version = document.find("version");
    if (version == document.end() || !version->is_number_unsigned() || version->get<uint64_t>() < 1)
    {
        return makeError(ErrorCode::ParseError, "{}: /version: must be a whole number of at least 1", sourceName);
    }
    const uint64_t fileVersion = version->get<uint64_t>();
    if (fileVersion > kSceneFormatVersion)
    {
        return makeError(ErrorCode::Unsupported,
                         "{}: /version: the file is version {}, but this engine reads up to version {}", sourceName,
                         fileVersion, kSceneFormatVersion);
    }
    if (!document.contains("data"))
    {
        return makeError(ErrorCode::ParseError, "{}: /data: is missing", sourceName);
    }
    for (uint64_t from = fileVersion; from < kSceneFormatVersion; ++from)
    {
        kSceneMigrations[from - 1](document["data"]);
    }
    return document;
}

} // namespace

std::string serializeScene(const Scene& scene, const ComponentRegistry& registry)
{
    // GameObject is a mutable handle; it is only used for reading here.
    Scene& readable = const_cast<Scene&>(scene);
    Json objects = Json::array();
    for (const Guid& root : scene.rootObjects())
    {
        appendObjects(readable.findByGuid(root), registry, objects);
    }

    Json data = Json::object();
    data["environment"] = environmentToJson(scene.environment(), registry);
    data["objects"] = std::move(objects);

    Json document = Json::object();
    document["format"] = std::string(kSceneFormat);
    document["version"] = kSceneFormatVersion;
    document["data"] = std::move(data);
    return document.dump(2) + "\n";
}

Result<void> deserializeScene(std::string_view text, std::string_view sourceName, const ComponentRegistry& registry,
                              Scene& scene)
{
    const Result<Json> document = parseDocument(text, sourceName);
    if (!document)
    {
        return std::unexpected(document.error());
    }
    const Json& data = (*document)["data"];

    // Load into a scratch scene first, so a file that fails half-way leaves `scene` untouched.
    Scene scratch;
    if (Result<void> checked = Reader(sourceName, registry, false).read(data, scratch); !checked)
    {
        return checked;
    }
    scene.clear();
    const Result<void> loaded = Reader(sourceName, registry, true).read(data, scene);
    RM_ASSERT(loaded.has_value(), "A scene that loaded once failed to load again");
    return loaded;
}

Result<void> saveScene(const std::filesystem::path& path, const Scene& scene, const ComponentRegistry& registry)
{
    return writeTextFileAtomically(path, serializeScene(scene, registry));
}

Result<void> loadScene(const std::filesystem::path& path, const ComponentRegistry& registry, Scene& scene)
{
    const Result<std::string> text = readTextFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return deserializeScene(*text, path.string(), registry, scene);
}

} // namespace rm

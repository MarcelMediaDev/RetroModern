// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Commands/SceneCommands.h
//  Description: Undoable scene edits: property changes, creating and deleting objects, adding and removing
//               components. Object subtrees are kept as rm.scene text, so undo restores GUIDs and every component.
// =====================================================================================================================

#pragma once

#include "Editor/Commands/Command.h"
#include "Engine/Core/Guid.h"
#include "Engine/Scene/SceneEnvironment.h"
#include "Engine/Scene/TypeInfo.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace rm
{
class ComponentRegistry;
class Scene;
} // namespace rm

namespace rm::editor
{

struct PropertyChange
{
    std::string property; // PropertyInfo::name
    PropertyValue before;
    PropertyValue after;
};

// Sets properties of one component of one object. Merges with a later change of the same properties.
class SetPropertiesCommand final : public ICommand
{
public:
    SetPropertiesCommand(Scene& scene, const ComponentRegistry& registry, Guid object, std::string component,
                         std::vector<PropertyChange> changes);

    [[nodiscard]] std::string name() const override;
    void execute() override;
    void undo() override;
    [[nodiscard]] bool canMergeWith(const ICommand& next) const override;
    [[nodiscard]] bool mergeWith(const ICommand& next) override;

private:
    void apply(bool after) const;

    Scene& m_scene;
    const ComponentRegistry& m_registry;
    Guid m_object;
    std::string m_component;
    std::vector<PropertyChange> m_changes;
};

// Adds objects saved with serializeObjects() (with their GUIDs) to the scene; undo destroys them.
class CreateObjectsCommand final : public ICommand
{
public:
    // The objects come back as roots, or as the last children of parent when it is a valid object.
    CreateObjectsCommand(Scene& scene, const ComponentRegistry& registry, std::string objectsText, std::string name,
                         Guid parent = {});

    [[nodiscard]] std::string name() const override { return m_name; }
    [[nodiscard]] std::size_t memoryBytes() const override { return 256 + m_text.size(); }
    void execute() override;
    void undo() override;

private:
    Scene& m_scene;
    const ComponentRegistry& m_registry;
    std::string m_text;
    std::string m_name;
    Guid m_parent;
    std::vector<Guid> m_roots;
};

// Moves an object to another place among its siblings.
class SetSiblingIndexCommand final : public ICommand
{
public:
    // efore is where the object is now (or will be when the command runs), fter where it goes.
    SetSiblingIndexCommand(Scene& scene, Guid object, std::size_t before, std::size_t after, std::string name);

    [[nodiscard]] std::string name() const override { return m_name; }
    void execute() override;
    void undo() override;

private:
    Scene& m_scene;
    Guid m_object;
    std::size_t m_before = 0;
    std::size_t m_after = 0;
    std::string m_name;
};

// Destroys objects and their children; undo restores them at the same places in the hierarchy.
class DeleteObjectsCommand final : public ICommand
{
public:
    // Asserts that there are objects and that they exist. None may be inside another (see selectedRoots()).
    DeleteObjectsCommand(Scene& scene, const ComponentRegistry& registry, std::vector<Guid> objects);

    [[nodiscard]] std::string name() const override { return m_name; }
    [[nodiscard]] std::size_t memoryBytes() const override { return 256 + m_text.size(); }
    void execute() override;
    void undo() override;

private:
    struct Deleted
    {
        Guid id;
        std::size_t siblingIndex = 0;
    };

    Scene& m_scene;
    const ComponentRegistry& m_registry;
    std::vector<Deleted> m_objects; // by ascending sibling index
    std::string m_name;
    std::string m_text;
};

// Replaces the scene's environment (sky and fog). Merges with a later environment change in the same edit.
class SetEnvironmentCommand final : public ICommand
{
public:
    SetEnvironmentCommand(Scene& scene, SceneEnvironment before, SceneEnvironment after, std::string name);

    [[nodiscard]] std::string name() const override { return m_name; }
    void execute() override;
    void undo() override;
    [[nodiscard]] bool canMergeWith(const ICommand& next) const override;
    [[nodiscard]] bool mergeWith(const ICommand& next) override;

private:
    Scene& m_scene;
    SceneEnvironment m_before;
    SceneEnvironment m_after;
    std::string m_name;
};

// Adds a component with its default values, or removes one; undoing a removal restores its property values.
class ComponentCommand final : public ICommand
{
public:
    enum class Action : uint8_t
    {
        Add,
        Remove,
    };

    // Asserts that the object exists and that the component is registered and not scene-managed.
    ComponentCommand(Scene& scene, const ComponentRegistry& registry, Guid object, std::string component,
                     Action action);

    [[nodiscard]] std::string name() const override;
    void execute() override;
    void undo() override;

private:
    void add() const;
    void remove() const;

    Scene& m_scene;
    const ComponentRegistry& m_registry;
    Guid m_object;
    std::string m_component;
    Action m_action;
    std::vector<std::pair<std::string, PropertyValue>> m_values; // the removed component's properties
};

} // namespace rm::editor

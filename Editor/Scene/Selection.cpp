// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/Selection.cpp
//  Description: Implementation of the editor selection.
// =====================================================================================================================

#include "Editor/Scene/Selection.h"

#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"

#include <algorithm>

namespace rm::editor
{

void Selection::select(const Guid& object)
{
    m_objects.clear();
    if (object.isValid())
    {
        m_objects.push_back(object);
    }
}

void Selection::add(const Guid& object)
{
    if (!object.isValid())
    {
        return;
    }
    remove(object);
    m_objects.push_back(object);
}

void Selection::toggle(const Guid& object)
{
    if (isSelected(object))
    {
        remove(object);
    }
    else
    {
        add(object);
    }
}

void Selection::set(std::span<const Guid> objects)
{
    m_objects.clear();
    for (const Guid& object : objects)
    {
        add(object);
    }
}

const Guid& Selection::object() const
{
    static const Guid kNone;
    return m_objects.empty() ? kNone : m_objects.back();
}

bool Selection::isSelected(const Guid& object) const
{
    return object.isValid() && std::ranges::find(m_objects, object) != m_objects.end();
}

void Selection::remove(const Guid& object)
{
    std::erase(m_objects, object);
}

std::vector<Guid> selectedRoots(Scene& scene, const Selection& selection)
{
    std::vector<Guid> roots;
    for (const Guid& id : selection.objects())
    {
        const GameObject object = scene.findByGuid(id);
        if (!object.isValid())
        {
            continue;
        }
        bool insideSelected = false;
        for (GameObject parent = object.parent(); parent.isValid() && !insideSelected; parent = parent.parent())
        {
            insideSelected = selection.isSelected(parent.guid());
        }
        if (!insideSelected)
        {
            roots.push_back(id);
        }
    }
    return roots;
}

} // namespace rm::editor

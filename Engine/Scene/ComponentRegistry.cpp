// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/ComponentRegistry.cpp
//  Description: Lookups of registered component metadata.
// =====================================================================================================================

#include "Engine/Scene/ComponentRegistry.h"

#include <algorithm>

namespace rm
{

const ComponentInfo* ComponentRegistry::findComponent(std::string_view name) const
{
    const auto found = std::ranges::find_if(m_components, [name](const std::unique_ptr<ComponentInfo>& component)
                                            { return component->type.name == name; });
    return found == m_components.end() ? nullptr : found->get();
}

std::vector<const ComponentInfo*> ComponentRegistry::components() const
{
    std::vector<const ComponentInfo*> result;
    result.reserve(m_components.size());
    for (const auto& component : m_components)
    {
        result.push_back(component.get());
    }
    return result;
}

TypeInfo ComponentRegistry::makeTypeInfo(TypeDescription description)
{
    TypeInfo info;
    info.name = std::move(description.name);
    info.displayName = std::move(description.displayName);
    info.description = std::move(description.description);
    info.category = std::move(description.category);
    info.docLink = std::move(description.docLink);
    return info;
}

} // namespace rm

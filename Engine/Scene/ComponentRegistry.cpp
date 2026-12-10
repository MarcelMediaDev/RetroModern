// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/ComponentRegistry.cpp
//  Description: Lookups of registered component metadata and copying components between objects.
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

void ComponentRegistry::copyComponents(const GameObject& source, GameObject& target) const
{
    for (const auto& component : m_components)
    {
        if (!component->has(source))
        {
            continue;
        }
        if (!component->has(target))
        {
            component->add(target);
        }
        const void* from = component->getConst(source);
        void* to = component->get(target);
        for (const PropertyInfo& property : component->type.properties)
        {
            property.set(to, property.get(from));
        }
    }
    if (const auto* unknown = source.tryGetComponent<UnknownComponentsComponent>())
    {
        if (auto* existing = target.tryGetComponent<UnknownComponentsComponent>())
        {
            *existing = *unknown;
        }
        else
        {
            target.addComponent<UnknownComponentsComponent>(*unknown);
        }
    }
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

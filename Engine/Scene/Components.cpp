// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/Components.cpp
//  Description: Helpers of the core scene components.
// =====================================================================================================================

#include "Engine/Scene/Components.h"

#include <glm/gtc/matrix_transform.hpp>

namespace rm
{

glm::mat4 TransformComponent::localMatrix() const
{
    return glm::scale(glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(rotation), scale);
}

} // namespace rm

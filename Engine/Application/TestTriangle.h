// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Application/TestTriangle.h
//  Description: Phase 1 render check: a vertex-coloured triangle drawn through the public renderer API. Used by
//               the editor and runtime until scenes exist (Phase 2/4), then removed.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Renderer/RenderTypes.h"

namespace rm
{

class Renderer;

class TestTriangle
{
public:
    [[nodiscard]] Result<void> create(Renderer& renderer);
    void draw(Renderer& renderer) const;

private:
    MeshHandle m_mesh;
    ShaderHandle m_shader;
};

} // namespace rm

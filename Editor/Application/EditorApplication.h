// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.h
//  Description: The editor application. In Phase 1 it only opens the editor window and draws the test triangle;
//               the editor interface is added in Phase 5.
// =====================================================================================================================

#pragma once

#include "Engine/Application/Application.h"
#include "Engine/Application/TestTriangle.h"

namespace rm::editor
{

class EditorApplication final : public Application
{
public:
    EditorApplication();

protected:
    Result<void> onInit() override;
    void onRender() override;

private:
    TestTriangle m_triangle;
};

} // namespace rm::editor

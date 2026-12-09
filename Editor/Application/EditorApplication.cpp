// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.cpp
//  Description: Implementation of the editor application.
// =====================================================================================================================

#include "Editor/Application/EditorApplication.h"

namespace rm::editor
{

namespace
{

ApplicationDesc editorDesc()
{
    ApplicationDesc desc;
    desc.name = "RetroModernEditor";
    desc.window.title = "RetroModern Editor";
    desc.window.width = 1600;
    desc.window.height = 900;
    return desc;
}

} // namespace

EditorApplication::EditorApplication()
    : Application(editorDesc())
{
}

Result<void> EditorApplication::onInit()
{
    return m_triangle.create(renderer());
}

void EditorApplication::onRender()
{
    m_triangle.draw(renderer());
}

} // namespace rm::editor

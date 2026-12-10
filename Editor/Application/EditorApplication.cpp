// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.cpp
//  Description: Implementation of the editor application.
// =====================================================================================================================

#include "Editor/Application/EditorApplication.h"

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Renderer/RenderPresets.h"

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
    if (Result<void> builtins = registerBuiltinResources(renderer(), m_resources); !builtins)
    {
        return builtins;
    }
    if (Result<void> showcase = ShowcaseScene::registerResources(renderer(), m_resources); !showcase)
    {
        return showcase;
    }
    m_showcase.create(m_scene);
    return {};
}

void EditorApplication::onUpdate(float deltaSeconds)
{
    m_showcase.update(m_scene, deltaSeconds);
}

void EditorApplication::onRender(FrameView& frame)
{
    frame.settings = modernLowPolyPreset();
    m_sceneRenderer.buildFrame(m_scene, m_resources, frame);
    frame.grid = GridSettings{};
}

} // namespace rm::editor

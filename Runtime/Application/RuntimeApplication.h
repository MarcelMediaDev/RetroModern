// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Runtime/Application/RuntimeApplication.h
//  Description: The standalone player application. For now it sets up default input actions and shows the
//               showcase scene; later it loads and runs a packaged project.
// =====================================================================================================================

#pragma once

#include "Engine/Application/Application.h"
#include "Engine/Application/ShowcaseScene.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneRenderer.h"

namespace rm
{

class RuntimeApplication final : public Application
{
public:
    RuntimeApplication();

protected:
    Result<void> onInit() override;
    void onUpdate(float deltaSeconds) override;
    void onRender(FrameView& frame) override;

private:
    ResourceRegistry m_resources;
    Scene m_scene;
    SceneRenderer m_sceneRenderer;
    ShowcaseScene m_showcase;
    // Starts as the Modern Low-Poly preset; keys change single fields or switch presets. Fog comes from the scene.
    RenderSettings m_settings;
    float m_secondsSinceStats = 0.0f;
};

} // namespace rm

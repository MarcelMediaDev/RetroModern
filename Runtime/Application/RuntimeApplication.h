// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Runtime/Application/RuntimeApplication.h
//  Description: The standalone player application. In Phase 1 it sets up default input actions and draws the
//               test triangle; later it loads and runs a packaged project.
// =====================================================================================================================

#pragma once

#include "Engine/Application/Application.h"
#include "Engine/Application/TestTriangle.h"

namespace rm
{

class RuntimeApplication final : public Application
{
public:
    RuntimeApplication();

protected:
    Result<void> onInit() override;
    void onUpdate(float deltaSeconds) override;
    void onRender() override;

private:
    TestTriangle m_triangle;
    bool m_alternateBackground = false;
};

} // namespace rm

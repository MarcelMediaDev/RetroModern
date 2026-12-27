// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-19
//  File:        Engine/Application/GuestWorld.cpp
//  Description: Starts, steps and renders a guest project for its host.
// =====================================================================================================================

#include "Engine/Application/GuestWorld.h"

#include "Engine/Application/ProjectWorld.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/UI/WorldScreens.h"

namespace rm
{

GuestWorld::GuestWorld() = default;
GuestWorld::~GuestWorld()
{
    stop();
}

void GuestWorld::service(ScriptWorld& host, Renderer& renderer, AudioOutput audio)
{
    if (auto request = host.takeGuestRequest())
    {
        stop();
        if (!request->empty())
        {
            auto world = std::make_unique<ProjectWorld>();
            if (auto started = world->start(*request, renderer, audio, ProjectRole::Guest); started)
            {
                m_world = std::move(world);
                m_renderer = &renderer;
                RM_LOG_INFO("Runtime", "Started guest project {}", pathToUtf8(request->stem()));
            }
            else
            {
                world->stop();
                RM_LOG_ERROR("Runtime", "Guest project {} failed to start: {}", pathToUtf8(request->stem()),
                             started.error().message);
            }
        }
    }
    host.setGuestRunning(running());
}

void GuestWorld::stop()
{
    if (m_world)
    {
        m_world->stop();
        m_world.reset();
    }
    if (m_shown && m_renderer)
        m_renderer->documents().setView(std::nullopt);
    m_shown = false;
}

void GuestWorld::fixedUpdate(float seconds)
{
    if (m_world)
        m_world->fixedUpdate(seconds);
}

void GuestWorld::update(ScriptWorld& host, float seconds, const InputState& input,
                        std::optional<ScriptPointer> hostPointer)
{
    auto messages = host.takeMessages();
    if (!m_world)
        return;
    const bool focused = host.guestFocused();
    m_input = focused ? input : InputState{};
    m_pointer.reset();
    if (const auto view = host.screens().viewPointer(); focused && view)
        m_pointer = ScriptPointer{.ndc = *view,
                                  .aspectRatio = static_cast<float>(kWidth) / static_cast<float>(kHeight),
                                  .down = hostPointer && hostPointer->down};
    if (auto* scripts = m_world->scripts())
    {
        scripts->screens().shareSession(host.screens());
        scripts->deliver(std::move(messages));
    }
    static_cast<void>(m_world->update(seconds, m_input, m_pointer));
    if (auto* scripts = m_world->scripts())
    {
        // A guest scene request can replace the script world during update.
        scripts->screens().shareSession(host.screens());
        host.deliver(scripts->takeMessages());
    }
}

bool GuestWorld::render(Renderer& renderer, float alpha)
{
    if (!m_world)
        return false;
    FrameView frame{.width = kWidth, .height = kHeight, .output = FrameOutput::Texture, .target = kTarget};
    m_world->render(frame, renderer, m_input, alpha, 1.0f);
    renderer.render(frame);
    if (!m_shown)
    {
        renderer.documents().setView(kTarget);
        m_shown = true;
    }
    return true;
}

} // namespace rm

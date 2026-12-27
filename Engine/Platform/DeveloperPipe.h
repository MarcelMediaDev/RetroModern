// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-20
//  File:        Engine/Platform/DeveloperPipe.h
//  Description: Local development transport and frame-thread dispatch boundary.
// =====================================================================================================================

#pragma once

#if defined(RM_ENABLE_ASSERTS)
#include <functional>
#include <memory>
#include <string>
#include <string_view>

namespace rm
{
// One local client at a time. Only the frame thread interprets requests.
class DeveloperPipe
{
public:
    DeveloperPipe();
    ~DeveloperPipe();
    DeveloperPipe(const DeveloperPipe&) = delete;
    DeveloperPipe& operator=(const DeveloperPipe&) = delete;

    [[nodiscard]] std::string_view name() const;
    void poll(const std::function<std::string(std::string_view)>& dispatch);

private:
    struct State;
    std::unique_ptr<State> m_state;
};
} // namespace rm
#endif

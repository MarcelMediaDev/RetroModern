// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-17
//  File:        Engine/UI/ScreenMovie.h
//  Description: Bounded local AVI playback for a focused world document.
// =====================================================================================================================

#pragma once
#include "Engine/Renderer/RenderTypes.h"
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace rm::detail
{
class ScreenMovie
{
public:
    using Reader = std::function<bool(const std::string&, std::string&)>;
    explicit ScreenMovie(Reader reader);
    ~ScreenMovie();
    // Called on the game thread. Returns 0 while opening, -1 on failure, otherwise duration.
    float request(std::string_view path, float time);
    const TextureData& image() const { return m_image; }
    const auto& samples() const { return m_samples; }
    bool changed() const { return m_changed; }

private:
    void run(Reader reader);
    std::mutex m_mutex;
    std::condition_variable m_wake;
    std::string m_path;
    int m_requested = -1;
    bool m_pending = false, m_stop = false, m_changed = false;
    TextureData m_ready, m_image;
    float m_duration = 0.f;
    std::shared_ptr<const std::vector<int16_t>> m_samples, m_readySamples;
    std::jthread m_worker;
};
} // namespace rm::detail

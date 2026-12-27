// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-17
//  File:        Engine/UI/ScreenMovie.cpp
//  Description: Read local Motion JPEG and PCM on a single latest-frame worker.
// =====================================================================================================================

#include "Engine/UI/ScreenMovie.h"

#include "Engine/Assets/TextureImporter.h"

#include <algorithm>
#include <cstring>

namespace rm::detail
{
namespace
{
// Restricted AVI profile. No external references, inter-frame dependencies or arbitrary codecs.
uint32_t word(std::string_view bytes, size_t offset)
{
    uint32_t result;
    std::memcpy(&result, bytes.data() + offset, sizeof(result));
    return result;
}
struct Clip
{
    std::string bytes;
    std::vector<std::string_view> frames;
    std::shared_ptr<std::vector<int16_t>> pcm = std::make_shared<std::vector<int16_t>>();
    bool video = false, audio = false, header = false;

    bool chunks(std::string_view data, std::string_view parent)
    {
        while (!data.empty())
        {
            if (data.size() < 8)
                return false;
            const size_t size = word(data, 4);
            const size_t padded = size + (size & 1);
            if (padded > data.size() - 8)
                return false;
            auto tag = data.substr(0, 4);
            auto part = data.substr(8, size);
            data.remove_prefix(8 + padded);
            if (tag == "LIST")
            {
                if (size < 4)
                    return false;
                const auto type = part.substr(0, 4);
                if ((parent == "AVI " && (type == "hdrl" || type == "movi")) || (parent == "hdrl" && type == "strl"))
                    if (!chunks(part.substr(4), type))
                        return false;
            }
            else if (parent == "hdrl" && tag == "avih")
                header = size >= 40 && word(part, 0) == 50000 && word(part, 24) == 2 && word(part, 32) == 320 &&
                         word(part, 36) == 180;
            else if (parent == "strl" && tag == "strf")
            {
                if (size >= 20 && part.substr(16, 4) == "MJPG")
                    video = true;
                if (size >= 16 && word(part, 0) == 0x10001 && word(part, 4) == 24000 && word(part, 12) == 0x100002)
                    audio = true;
            }
            else if (parent == "movi" && tag == "00dc")
            {
                if (size < 4 || frames.size() >= 600 || !part.starts_with("\xff\xd8"))
                    return false;
                frames.push_back(part);
            }
            else if (parent == "movi" && tag == "01wb")
            {
                if (size == 0 || size % 2 != 0 || pcm->size() + size / 2 > 720000)
                    return false;
                const size_t old = pcm->size();
                pcm->resize(old + size / 2);
                std::memcpy(pcm->data() + old, part.data(), size);
            }
        }
        return true;
    }
    bool index()
    {
        return bytes.size() >= 12 && bytes.size() <= 8388608 && bytes.starts_with("RIFF") &&
               word(bytes, 4) == bytes.size() - 8 && bytes.compare(8, 4, "AVI ") == 0 &&
               chunks(std::string_view(bytes).substr(12), "AVI ") && header && video && audio && !frames.empty() &&
               pcm->size() == frames.size() * 1200;
    }
};
} // namespace
ScreenMovie::ScreenMovie(Reader reader)
    : m_worker([this, read = std::move(reader)]() { run(read); })
{
}
ScreenMovie::~ScreenMovie()
{
    {
        std::lock_guard lock(m_mutex);
        m_stop = true;
    }
    m_wake.notify_one();
}

float ScreenMovie::request(std::string_view path, float time)
{
    std::lock_guard lock(m_mutex);
    m_changed = false;
    if (m_path != path)
    {
        m_path = path;
        m_requested = -1;
        m_ready = {};
        m_readySamples.reset();
        m_samples.reset();
        m_duration = 0.f;
    }
    if (m_duration < 0)
        return -1;
    if (!m_ready.pixels.empty())
    {
        m_image = std::move(m_ready);
        m_changed = true;
        m_samples = m_readySamples;
    }
    int index = static_cast<int>(std::clamp(time, 0.f, 30.f) * 20.f);
    if (m_requested != index)
    {
        m_requested = index;
        m_pending = true;
        m_wake.notify_one();
    }
    return m_duration;
}
void ScreenMovie::run(Reader reader)
{
    Clip clip;
    std::string current;
    bool valid = false;
    for (;;)
    {
        std::unique_lock lock(m_mutex);
        m_wake.wait(lock, [this] { return m_stop || m_pending; });
        if (m_stop)
            return;
        m_pending = false;
        const int index = m_requested;
        const bool switching = current != m_path;
        if (switching)
            current = m_path;
        lock.unlock();
        if (switching)
        {
            clip = Clip{};
            valid = reader(current, clip.bytes) && clip.index();
        }
        TextureData frame;
        if (valid)
        {
            auto decoded = decodeImage(clip.frames[std::min(static_cast<size_t>(index), clip.frames.size() - 1)],
                                       current, true, 320);
            if (decoded && decoded->width == 320 && decoded->height == 180)
            {
                frame = std::move(*decoded);
                constexpr int stride = 320 * 4;
                for (int i = 0; i < 90; ++i)
                    std::swap_ranges(frame.pixels.data() + i * stride, frame.pixels.data() + (i + 1) * stride,
                                     frame.pixels.data() + (179 - i) * stride);
            }
        }
        lock.lock();
        if (current != m_path)
            continue;
        m_duration = frame.pixels.empty() ? -1.f : static_cast<float>(clip.frames.size()) / 20.f;
        m_ready = std::move(frame);
        m_readySamples = clip.pcm;
    }
}
} // namespace rm::detail

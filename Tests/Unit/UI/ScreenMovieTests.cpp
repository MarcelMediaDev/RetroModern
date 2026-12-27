// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-17
//  File:        Tests/Unit/UI/ScreenMovieTests.cpp
//  Description: Exercise the world screen movie worker with an in-memory AVI and damaged variants.
// =====================================================================================================================

#include "Engine/UI/ScreenMovie.h"

#include <catch2/catch_test_macros.hpp>
#include <stb_image_write.h>

#include <chrono>
#include <string>
#include <thread>
#include <vector>

namespace
{
std::string u32(uint32_t word)
{
    return {reinterpret_cast<const char*>(&word), sizeof(word)};
}

std::string chunk(std::string tag, const std::string& data)
{
    return tag + u32(static_cast<uint32_t>(data.size())) + data + std::string(data.size() % 2, '\0');
}

std::string singleFrame(size_t samples)
{
    const std::vector<unsigned char> pixels(320 * 180 * 3, 128);
    std::string jpeg;
    const auto write = [](void* out, void* bytes, int count)
    { static_cast<std::string*>(out)->append(static_cast<char*>(bytes), count); };
    REQUIRE(stbi_write_jpg_to_func(write, &jpeg, 320, 180, 3, pixels.data(), 85) != 0);
    const auto avih = u32(50000) + std::string(20, '\0') + u32(2) + u32(0) + u32(320) + u32(180);
    const auto picture = chunk("LIST", "strl" + chunk("strf", std::string(16, '\0') + "MJPG"));
    const auto sound = chunk("LIST", "strl" + chunk("strf", u32(65537) + u32(24000) + u32(48000) + u32(0x100002)));
    const auto header = chunk("LIST", "hdrl" + chunk("avih", avih) + picture + sound);
    const auto media = chunk("LIST", "movi" + chunk("00dc", jpeg) + chunk("01wb", std::string(samples * 2, '\0')));
    return chunk("RIFF", "AVI " + header + media);
}
} // namespace

TEST_CASE("World screen movies reject damaged files and recover on a new clip", "[ui]")
{
    const auto valid = singleFrame(1200);
    const auto shortAudio = singleFrame(1199);
    rm::detail::ScreenMovie movie(
        [&](const std::string& name, std::string& bytes)
        {
            bytes = name == "short" ? shortAudio : valid;
            if (name == "truncated")
                bytes.pop_back();
            return true;
        });
    const auto open = [&](const char* name)
    {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        float duration = 0;
        do
        {
            duration = movie.request(name, 0.f);
            std::this_thread::yield();
        } while (duration == 0 && std::chrono::steady_clock::now() < deadline);
        return duration;
    };
    REQUIRE(open("truncated") < 0);
    REQUIRE(open("short") < 0);
    REQUIRE(open("good") == .05f);
    REQUIRE(movie.changed());
    REQUIRE(movie.samples());
    CHECK(movie.samples()->size() == 1200);
    CHECK(movie.image().pixels.size() == 320 * 180 * 4);
    CHECK(movie.request("good", .01f) == .05f);
    CHECK_FALSE(movie.changed());
}

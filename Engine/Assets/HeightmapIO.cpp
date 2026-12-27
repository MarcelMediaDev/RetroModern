// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/HeightmapIO.cpp
//  Description: Implementation of heightmap reading and writing; stb_image_write is compiled in this file only.
// =====================================================================================================================
#include "Engine/Assets/HeightmapIO.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Geometry/Heightfield.h"
#if defined(RM_ENABLE_ASSERTS)
#include "Engine/Renderer/Renderer.h"
#endif

#include <stb_image.h>

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>

// Static, so it does not clash with the implementation the tests compile for writing test images.
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

namespace rm
{

namespace
{

constexpr uint32_t kMinSide = 3;
constexpr uint32_t kMaxSide = geometry::kMaxTerrainCells + 1;

struct StbiDeleter
{
    void operator()(stbi_us* pixels) const { stbi_image_free(pixels); }
};

Result<void> checkSide(uint64_t side, const std::string& name)
{
    if (side < kMinSide || side > kMaxSide)
    {
        return makeError(ErrorCode::InvalidArgument, "{}: the heightmap is {} samples wide; it must be from {} to {}",
                         name, side, kMinSide, kMaxSide);
    }
    return {};
}

Result<HeightmapSamples> decodePng(const std::string& bytes, const std::string& name)
{
    if (bytes.empty() || bytes.size() > static_cast<std::size_t>(INT_MAX))
    {
        return makeError(ErrorCode::ParseError, "{}: the image file is empty or too large", name);
    }
    int width = 0;
    int height = 0;
    int channels = 0;
    constexpr int kGrey = 1;
    const std::unique_ptr<stbi_us, StbiDeleter> pixels(stbi_load_16_from_memory(
        reinterpret_cast<const stbi_uc*>(bytes.data()), static_cast<int>(bytes.size()), &width, &height, &channels, kGrey));
    if (!pixels)
    {
        return makeError(ErrorCode::ParseError, "{}: not a readable PNG image ({})", name, stbi_failure_reason());
    }
    if (width != height)
    {
        return makeError(ErrorCode::InvalidArgument, "{}: the heightmap must be square but is {} x {}", name, width,
                         height);
    }
    if (const Result<void> fits = checkSide(static_cast<uint64_t>(width), name); !fits)
    {
        return std::unexpected(fits.error());
    }
    HeightmapSamples samples{.side = static_cast<uint32_t>(width), .values = {}};
    samples.values.assign(pixels.get(), pixels.get() + static_cast<std::size_t>(width) * height);
    return samples;
}

Result<HeightmapSamples> decodeRaw(const std::string& bytes, const std::string& name)
{
    if (bytes.size() % 2 != 0)
    {
        return makeError(ErrorCode::ParseError, "{}: a RAW heightmap holds 16-bit samples, so its size must be even", name);
    }
    const std::size_t count = bytes.size() / 2;
    const auto side = static_cast<uint64_t>(std::llround(std::sqrt(static_cast<double>(count))));
    if (side * side != count)
    {
        return makeError(ErrorCode::InvalidArgument, "{}: a RAW heightmap must be square, but {} samples are not", name,
                         count);
    }
    if (const Result<void> fits = checkSide(side, name); !fits)
    {
        return std::unexpected(fits.error());
    }
    HeightmapSamples samples{.side = static_cast<uint32_t>(side), .values = std::vector<uint16_t>(count)};
    std::memcpy(samples.values.data(), bytes.data(), bytes.size());
    return samples;
}

void appendBytes(void* context, void* data, int size)
{
    static_cast<std::string*>(context)->append(static_cast<const char*>(data), static_cast<std::size_t>(size));
}

} // namespace

Result<HeightmapSamples> loadHeightmap(const std::filesystem::path& path)
{
    const Result<std::string> bytes = readTextFile(path);
    if (!bytes)
    {
        return std::unexpected(bytes.error());
    }
    const std::string name = pathToUtf8(path);
    std::string extension = pathToUtf8(path.extension());
    std::ranges::transform(extension, extension.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (extension == ".raw" || extension == ".r16")
    {
        return decodeRaw(*bytes, name);
    }
    return decodePng(*bytes, name);
}

#if defined(RM_ENABLE_ASSERTS)
Result<void> saveCapture(const std::filesystem::path& path, const CapturedFrame& frame)
{
    const size_t count = size_t{frame.width} * frame.height;
    if (!count || count > 4096u * 4096u || count != frame.pixels.size())
        return makeError(ErrorCode::InvalidArgument, "Invalid or oversized capture dimensions");

    std::vector<uint8_t> rgb(count * 3);
    auto* dest = rgb.data();
    for (uint32_t y = frame.height; y > 0; --y)
    {
        const auto* row = frame.pixels.data() + size_t{y - 1} * frame.width;
        for (uint32_t x = 0; x < frame.width; ++x)
        {
            *dest++ = static_cast<uint8_t>(row[x] >> 16);
            *dest++ = static_cast<uint8_t>(row[x] >> 8);
            *dest++ = static_cast<uint8_t>(row[x]);
        }
    }
    std::string png;
    if (!stbi_write_png_to_func(appendBytes, &png, static_cast<int>(frame.width), static_cast<int>(frame.height), 3,
                                rgb.data(), static_cast<int>(frame.width * 3)))
        return makeError(ErrorCode::IoError, "Capture PNG encoding failed");
    return writeTextFileAtomically(path, png);
}
#endif

Result<void> saveHeightmapPng(const std::filesystem::path& path, const HeightmapSamples& samples)
{
    std::vector<uint8_t> grey(samples.values.size());
    for (std::size_t index = 0; index < grey.size(); ++index)
    {
        grey[index] = static_cast<uint8_t>(samples.values[index] >> 8U);
    }
    std::string png;
    const int side = static_cast<int>(samples.side);
    if (stbi_write_png_to_func(appendBytes, &png, side, side, 1, grey.data(), side) == 0)
    {
        return makeError(ErrorCode::IoError, "The heightmap image could not be encoded");
    }
    return writeTextFileAtomically(path, png);
}

Result<void> saveHeightmapRaw(const std::filesystem::path& path, const HeightmapSamples& samples)
{
    std::string bytes(samples.values.size() * 2, '\0');
    std::memcpy(bytes.data(), samples.values.data(), bytes.size());
    return writeTextFileAtomically(path, bytes);
}

} // namespace rm
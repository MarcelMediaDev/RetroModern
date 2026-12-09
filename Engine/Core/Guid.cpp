// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/Guid.cpp
//  Description: GUID generation (random, RFC 9562 version 4 layout), parsing from 32 hex characters and
//               conversion back to a lowercase hex string.
// =====================================================================================================================

#include "Engine/Core/Guid.h"

#include <array>
#include <random>

namespace rm
{

namespace
{

constexpr std::array<char, 16> kHexDigits = {'0', '1', '2', '3', '4', '5', '6', '7',
                                             '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};

int hexValue(char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f')
    {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F')
    {
        return c - 'A' + 10;
    }
    return -1;
}

std::mt19937_64& generator()
{
    thread_local std::mt19937_64 engine = []
    {
        std::random_device device;
        std::seed_seq seed{device(), device(), device(), device(), device(), device(), device(), device()};
        return std::mt19937_64(seed);
    }();
    return engine;
}

} // namespace

Guid Guid::generate()
{
    std::mt19937_64& engine = generator();
    uint64_t high = engine();
    uint64_t low = engine();

    // RFC 9562 version 4 / variant 10 bits; this also guarantees a generated GUID is never nil.
    high = (high & 0xffffffffffff0fffULL) | 0x0000000000004000ULL;
    low = (low & 0x3fffffffffffffffULL) | 0x8000000000000000ULL;
    return Guid(high, low);
}

Result<Guid> Guid::parse(std::string_view text)
{
    if (text.size() != kStringLength)
    {
        return makeError(ErrorCode::ParseError, "GUID '{}' must be {} hex characters, got {}", text, kStringLength,
                         text.size());
    }

    std::array<uint64_t, 2> halves{};
    for (std::size_t i = 0; i < kStringLength; ++i)
    {
        const int value = hexValue(text[i]);
        if (value < 0)
        {
            return makeError(ErrorCode::ParseError, "GUID '{}' contains non-hex character at position {}", text, i);
        }
        uint64_t& half = halves[i / 16];
        half = (half << 4U) | static_cast<uint64_t>(value);
    }
    return Guid(halves[0], halves[1]);
}

std::string Guid::toString() const
{
    std::string text(kStringLength, '0');
    for (std::size_t i = 0; i < 16; ++i)
    {
        const unsigned shift = static_cast<unsigned>((15 - i) * 4);
        text[i] = kHexDigits[(m_high >> shift) & 0xFU];
        text[i + 16] = kHexDigits[(m_low >> shift) & 0xFU];
    }
    return text;
}

} // namespace rm

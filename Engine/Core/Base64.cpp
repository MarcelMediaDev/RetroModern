// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Core/Base64.cpp
//  Description: Base64 encoding and decoding.
// =====================================================================================================================

#include "Engine/Core/Base64.h"

#include <array>

namespace rm
{

namespace
{

constexpr std::string_view kAlphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

constexpr std::array<int8_t, 256> makeDecodeTable()
{
    std::array<int8_t, 256> table{};
    for (int8_t& entry : table)
    {
        entry = -1;
    }
    for (std::size_t i = 0; i < kAlphabet.size(); ++i)
    {
        table[static_cast<uint8_t>(kAlphabet[i])] = static_cast<int8_t>(i);
    }
    return table;
}

constexpr std::array<int8_t, 256> kDecode = makeDecodeTable();

} // namespace

std::string base64Encode(std::span<const uint8_t> bytes)
{
    std::string text;
    text.reserve((bytes.size() + 2) / 3 * 4);
    std::size_t i = 0;
    for (; i + 2 < bytes.size(); i += 3)
    {
        const uint32_t group = (uint32_t{bytes[i]} << 16U) | (uint32_t{bytes[i + 1]} << 8U) | bytes[i + 2];
        text.push_back(kAlphabet[(group >> 18U) & 63U]);
        text.push_back(kAlphabet[(group >> 12U) & 63U]);
        text.push_back(kAlphabet[(group >> 6U) & 63U]);
        text.push_back(kAlphabet[group & 63U]);
    }
    if (const std::size_t rest = bytes.size() - i; rest > 0)
    {
        uint32_t group = uint32_t{bytes[i]} << 16U;
        if (rest == 2)
        {
            group |= uint32_t{bytes[i + 1]} << 8U;
        }
        text.push_back(kAlphabet[(group >> 18U) & 63U]);
        text.push_back(kAlphabet[(group >> 12U) & 63U]);
        text.push_back(rest == 2 ? kAlphabet[(group >> 6U) & 63U] : '=');
        text.push_back('=');
    }
    return text;
}

Result<std::vector<uint8_t>> base64Decode(std::string_view text)
{
    if (text.size() % 4 != 0)
    {
        return makeError(ErrorCode::ParseError, "base64 text must have a length divisible by 4");
    }
    std::vector<uint8_t> bytes;
    bytes.reserve(text.size() / 4 * 3);
    for (std::size_t i = 0; i < text.size(); i += 4)
    {
        const bool last = i + 4 == text.size();
        uint32_t group = 0;
        std::size_t padding = 0;
        for (std::size_t j = 0; j < 4; ++j)
        {
            const char c = text[i + j];
            if (c == '=' && last && j >= 2)
            {
                ++padding;
                group <<= 6U;
                continue;
            }
            const int8_t value = kDecode[static_cast<uint8_t>(c)];
            if (value < 0 || padding > 0)
            {
                return makeError(ErrorCode::ParseError, "base64 text has an invalid character at {}", i + j);
            }
            group = (group << 6U) | static_cast<uint32_t>(value);
        }
        bytes.push_back(static_cast<uint8_t>(group >> 16U));
        if (padding < 2)
        {
            bytes.push_back(static_cast<uint8_t>(group >> 8U));
        }
        if (padding < 1)
        {
            bytes.push_back(static_cast<uint8_t>(group));
        }
    }
    return bytes;
}

} // namespace rm

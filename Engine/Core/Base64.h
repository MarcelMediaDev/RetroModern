// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Core/Base64.h
//  Description: Base64 text (RFC 4648, with padding) for binary arrays stored inside JSON files.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rm
{

[[nodiscard]] std::string base64Encode(std::span<const uint8_t> bytes);

// Fails with ParseError when the text has characters outside the alphabet, a wrong length or bad padding.
[[nodiscard]] Result<std::vector<uint8_t>> base64Decode(std::string_view text);

} // namespace rm

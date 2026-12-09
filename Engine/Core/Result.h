// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/Result.h
//  Description: Engine error handling vocabulary: ErrorCode, Error, Result<T> (std::expected) and the
//               makeError helper.
// =====================================================================================================================

#pragma once

#include <cstdint>
#include <expected>
#include <format>
#include <string>
#include <string_view>
#include <utility>

namespace rm
{

enum class ErrorCode : uint8_t
{
    InvalidArgument,
    NotFound,
    IoError,
    ParseError,
    Unsupported,
    Internal,
};

[[nodiscard]] std::string_view toString(ErrorCode code);

struct Error
{
    ErrorCode code = ErrorCode::Internal;
    std::string message;
};

template <typename T>
using Result = std::expected<T, Error>;

template <typename... Args>
[[nodiscard]] std::unexpected<Error> makeError(ErrorCode code, std::format_string<Args...> fmt, Args&&... args)
{
    return std::unexpected<Error>(Error{code, std::format(fmt, std::forward<Args>(args)...)});
}

} // namespace rm

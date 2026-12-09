// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/Guid.h
//  Description: 128-bit persistent identifier used for scene objects and assets.
//               Provides generation, parsing, string conversion and hashing.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

namespace rm
{

// 128-bit persistent identifier for scene objects and assets. Serialized as 32 lowercase hex characters.
// The default-constructed (all-zero) value is the invalid/nil GUID.
class Guid
{
public:
    static constexpr std::size_t kStringLength = 32;

    constexpr Guid() = default;
    constexpr Guid(uint64_t high, uint64_t low)
        : m_high(high)
        , m_low(low)
    {
    }

    [[nodiscard]] static Guid generate();
    [[nodiscard]] static Result<Guid> parse(std::string_view text);

    [[nodiscard]] std::string toString() const;

    [[nodiscard]] constexpr bool isValid() const { return m_high != 0 || m_low != 0; }
    [[nodiscard]] constexpr uint64_t high() const { return m_high; }
    [[nodiscard]] constexpr uint64_t low() const { return m_low; }

    constexpr auto operator<=>(const Guid&) const = default;

private:
    uint64_t m_high = 0;
    uint64_t m_low = 0;
};

} // namespace rm

template <>
struct std::hash<rm::Guid>
{
    [[nodiscard]] std::size_t operator()(const rm::Guid& guid) const noexcept
    {
        const uint64_t mixed =
            guid.high() ^ (guid.low() + 0x9e3779b97f4a7c15ULL + (guid.high() << 6U) + (guid.high() >> 2U));
        return std::hash<uint64_t>{}(mixed);
    }
};

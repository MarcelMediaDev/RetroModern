// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Serialization/BinaryArray.h
//  Description: Binary arrays stored as base64 text inside JSON, shared by the geometry and terrain files.
// =====================================================================================================================
#pragma once

#include "Engine/Core/Base64.h"
#include "Engine/Core/Result.h"
#include "Engine/Serialization/JsonDocument.h"

#include <bit>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <vector>

namespace rm::detail
{

static_assert(std::endian::native == std::endian::little, "binary arrays are stored little-endian");

// {"count": n, "data": "<base64 of the values' bytes>"}
template <typename T>
Json binaryArrayJson(const std::vector<T>& values)
{
    std::vector<uint8_t> bytes(values.size() * sizeof(T));
    if (!bytes.empty())
    {
        std::memcpy(bytes.data(), values.data(), bytes.size());
    }
    Json array = Json::object();
    array["count"] = values.size();
    array["data"] = base64Encode(bytes);
    return array;
}

// The array `name` of the object `data` (found at /data/<name>) with `count` entries of T, at most `maxEntries`.
template <typename T>
Result<std::vector<T>> readBinaryArray(const Json& data, std::string_view name, std::string_view sourceName,
                                       uint64_t maxEntries)
{
    const auto found = data.find(name);
    if (found == data.end() || !found->is_object())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/{}: must be an array object with count and data",
                         sourceName, name);
    }
    const auto count = found->find("count");
    const auto text = found->find("data");
    if (count == found->end() || !count->is_number_unsigned() || text == found->end() || !text->is_string())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/{}: must have a whole number \"count\" and base64 \"data\"",
                         sourceName, name);
    }
    const uint64_t entries = count->get<uint64_t>();
    // Stops a damaged count from reserving gigabytes.
    if (entries > maxEntries)
    {
        return makeError(ErrorCode::ParseError, "{}: /data/{}/count: {} is too many entries", sourceName, name,
                         entries);
    }
    const Result<std::vector<uint8_t>> bytes = base64Decode(text->get<std::string>());
    if (!bytes)
    {
        return makeError(ErrorCode::ParseError, "{}: /data/{}/data: {}", sourceName, name, bytes.error().message);
    }
    if (bytes->size() != entries * sizeof(T))
    {
        return makeError(ErrorCode::ParseError, "{}: /data/{}/data: holds {} bytes but {} entries need {}",
                         sourceName, name, bytes->size(), entries, entries * sizeof(T));
    }
    std::vector<T> values(static_cast<std::size_t>(entries));
    if (!values.empty())
    {
        std::memcpy(values.data(), bytes->data(), bytes->size());
    }
    return values;
}

} // namespace rm::detail
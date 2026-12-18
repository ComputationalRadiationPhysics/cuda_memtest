#pragma once
#include <charconv>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>

template<class T> bool parse_unsigned(const char* text, T& out, T minimum = 0,
                                      T maximum = std::numeric_limits<T>::max())
{
    static_assert(std::is_unsigned<T>::value, "unsigned value required");
    if (!text || !*text) return false;
    T parsed{};
    const char* end = text + std::strlen(text);
    auto result = std::from_chars(text, end, parsed);
    if (result.ec != std::errc{} || result.ptr != end || parsed < minimum || parsed > maximum)
        return false;
    out = parsed;
    return true;
}

inline bool parse_hex64(const char* text, uint64_t& out)
{
    if (!text || text[0] != '0' || (text[1] != 'x' && text[1] != 'X') || !text[2])
        return false;
    uint64_t parsed = 0;
    auto end = text + std::strlen(text);
    auto result = std::from_chars(text + 2, end, parsed, 16);
    if (result.ec != std::errc{} || result.ptr != end) return false;
    out = parsed;
    return true;
}

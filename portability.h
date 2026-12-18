#pragma once

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <mutex>
#include <random>
#include <thread>

#if defined(_WIN32)
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#else
#    include <sys/stat.h>
#    include <sys/types.h>
#    include <unistd.h>
#endif

using memtest_clock = std::chrono::steady_clock;
using memtest_time_point = memtest_clock::time_point;

inline memtest_time_point memtest_now()
{
    return memtest_clock::now();
}

inline double memtest_seconds_since(
    const memtest_time_point& now,
    const memtest_time_point& start)
{
    return std::chrono::duration<double>(now - start).count();
}

inline void memtest_sleep_seconds(unsigned long long seconds)
{
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
}

inline bool memtest_localtime(std::time_t time, std::tm& result)
{
#if defined(_WIN32)
    return localtime_s(&result, &time) == 0;
#else
    return localtime_r(&time, &result) != nullptr;
#endif
}

inline bool memtest_gethostname(char* buffer, std::size_t length)
{
#if defined(_WIN32)
    if (buffer == nullptr || length == 0) {
        return false;
    }
    DWORD size = static_cast<DWORD>(length);
    if (GetComputerNameA(buffer, &size) == 0) {
        return false;
    }
    buffer[length - 1] = '\0';
    return true;
#else
    return ::gethostname(buffer, length) == 0;
#endif
}

inline unsigned int memtest_random_u32()
{
    static thread_local std::mt19937 rng([] {
        const auto now = static_cast<unsigned long long>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count());
        const auto thread_id = std::hash<std::thread::id>{}(std::this_thread::get_id());
        unsigned int seed = static_cast<unsigned int>(now ^ (now >> 32));
        seed ^= static_cast<unsigned int>(thread_id);
        return seed;
    }());
    return static_cast<unsigned int>(rng());
}

inline unsigned long long memtest_random_u64()
{
    const unsigned long long hi = memtest_random_u32();
    const unsigned long long lo = memtest_random_u32();
    return (hi << 32) | lo;
}

inline char* memtest_strdup(const char* text)
{
    if (text == nullptr) {
        return nullptr;
    }
    const std::size_t length = std::strlen(text) + 1;
    char* copy = static_cast<char*>(std::malloc(length));
    if (copy != nullptr) {
        std::memcpy(copy, text, length);
    }
    return copy;
}

inline bool memtest_mail_utility_available(const char* path)
{
#if defined(_WIN32)
    (void)path;
    return false;
#else
    struct stat statbuf;
    if (::stat(path, &statbuf) != 0) {
        return false;
    }
    return (S_IXOTH & statbuf.st_mode) != 0;
#endif
}

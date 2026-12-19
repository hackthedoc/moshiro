#pragma once

#include <format>
#include <source_location>
#include <string_view>

namespace Moshiro::Detail {

[[noreturn]]
void ReportFatal(
    const char* reason, std::source_location where, std::string_view message = {}) noexcept;

[[noreturn]]
inline void Fail(const char* reason, std::source_location where) noexcept {
    ReportFatal(reason, where);
}

template <typename... Args>
[[noreturn]]
void Fail(const char* reason, std::source_location where, std::format_string<Args...> fmt,
    Args&&... args) noexcept {
    try {
        ReportFatal(reason, where, std::format(fmt, std::forward<Args>(args)...));
    } catch (...) {
        ReportFatal(reason, where, "Could not format failure message");
    }
}

} // namespace Moshiro::Detail

#define MOSHIRO_DETAIL_FAIL(reason, ...)                                                           \
    ::Moshiro::Detail::Fail(reason, ::std::source_location::current() __VA_OPT__(, ) __VA_ARGS__)

#if MOSHIRO_ENABLE_ASSERTS

#define MOSHIRO_ASSERT(condition, ...)                                                             \
    do {                                                                                           \
        if (!static_cast<bool>(condition)) [[unlikely]] {                                          \
            MOSHIRO_DETAIL_FAIL("assertion failed: " #condition __VA_OPT__(, ) __VA_ARGS__);       \
        }                                                                                          \
    } while (false)

#else

#define MOSHIRO_ASSERT(...) ((void)0)

#endif

#define MOSHIRO_UNREACHABLE(...) MOSHIRO_DETAIL_FAIL("unreachable" __VA_OPT__(, ) __VA_ARGS__)

#define MOSHIRO_TODO(...) MOSHIRO_DETAIL_FAIL("unimplemented" __VA_OPT__(, ) __VA_ARGS__)

#include "Moshiro/Driver/Terminal.hpp"

#include <cstdlib>
#include <string_view>


#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif

    #ifndef NOMINMAX
        #define NOMINMMAX
    #endif

    #include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
    #include <unistd.h>
#endif

namespace Moshiro {

namespace {

[[nodiscard]]
bool IsColorDisabledByEnvironment() noexcept {
    const char* noColor = std::getenv("NO_COLOR");

    if (noColor != nullptr && noColor[0] != '\0') {
        return true;
    }

    const char* term = std::getenv("TERM");

    return term != nullptr && std::string_view{term} == "dumb";
}

[[nodiscard]]
bool EnableTerminalColors() noexcept {
#if defined (__WIN32)
    const HANDLE handle = GetStdHandle(STD_ERROR_HANDLE);

    if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
        return false;
    }

    DWORD mode = 0;

    if (!GetConsoleMode(handle, &mode)) {
        return false;
    }

    constexpr DWORD RequiredFlags = ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING;

    if ((mode & RequiredFlags) == RequiredFlags) {
        return true;
    }

    return SetConsoleMode(handle, mode | RequiredFlags) != 0;
#elif defined(__unix__) || defined(__APPLE__)
    return ::isatty(STDERR_FILENO) == 1;
#else
    return false;
#endif
}

} // namespace

[[nodiscard]]
ColorMode ResolveDiagnosticColor(ColorPreference preference) noexcept {
    switch (preference) {
    case ColorPreference::Never:
        return ColorMode::Never;

    case ColorPreference::Always:
        static_cast<void>(EnableTerminalColors());
        return ColorMode::Always;

    case ColorPreference::Auto:
        if (IsColorDisabledByEnvironment()) {
            return ColorMode::Never;
        }
        return EnableTerminalColors() ? ColorMode::Always : ColorMode::Never;
    }

    return ColorMode::Never;
}

} // namespace Moshiro

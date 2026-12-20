#pragma once

#include "Moshiro/Diagnostics/DiagnosticSeverity.hpp"

#include <cstdint>
#include <string_view>

namespace Moshiro {

enum class ColorMode : std::uint8_t {
    Never,
    Always,
};

namespace ansi {

inline constexpr std::string_view Reset = "\x1B[0m";

inline constexpr std::string_view Red = "\x1B[91m";
inline constexpr std::string_view BoldRed = "\x1B[1;91m";
inline constexpr std::string_view Yellow = "\x1B[93m";
inline constexpr std::string_view Cyan = "\x1B[96m";
inline constexpr std::string_view Green = "\x1B[92m";

[[nodiscard]]
constexpr std::string_view GetColor(DiagnosticSeverity severity) noexcept {
    switch (severity) {
    case DiagnosticSeverity::Note:
        return Cyan;

    case DiagnosticSeverity::Help:
        return Green;

    case DiagnosticSeverity::Warning:
        return Yellow;

    case DiagnosticSeverity::Error:
        return Red;

    case DiagnosticSeverity::Fatal:
        return BoldRed;
    }

    return {};
}

} // namespace ansi

} // namespace Moshiro

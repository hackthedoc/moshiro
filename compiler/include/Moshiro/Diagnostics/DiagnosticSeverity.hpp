#pragma once

#include <cstdint>
#include <string_view>

namespace Moshiro {

enum class DiagnosticSeverity : std::uint8_t {
    Note,
    Help,
    Warning,
    Error,
    Fatal,
};

[[nodiscard]]
constexpr std::string_view ToString(DiagnosticSeverity severity) noexcept {
    switch (severity) {
    case DiagnosticSeverity::Note:
        return "note";
    case DiagnosticSeverity::Help:
        return "help";
    case DiagnosticSeverity::Warning:
        return "warning";
    case DiagnosticSeverity::Error:
        return "error";
    case DiagnosticSeverity::Fatal:
        return "fatal";
    }

    return "unknown";
}

[[nodiscard]]
constexpr bool IsError(DiagnosticSeverity severity) noexcept {
    return severity >= DiagnosticSeverity::Error;
}

[[nodiscard]]
constexpr bool IsFatal(DiagnosticSeverity severity) noexcept {
    return severity == DiagnosticSeverity::Fatal;
}

} // namespace Moshiro

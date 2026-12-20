#pragma once

#include "Moshiro/Diagnostics/DiagnosticID.hpp"
#include "Moshiro/Diagnostics/DiagnosticSeverity.hpp"

#include <string_view>

namespace Moshiro {

struct DiagnosticInfo {
    DiagnosticID id;
    DiagnosticSeverity severity;
    std::string_view message;
};

[[nodiscard]]
DiagnosticInfo GetDiagnosticInfo(DiagnosticID id) noexcept;

} // namespace Moshiro

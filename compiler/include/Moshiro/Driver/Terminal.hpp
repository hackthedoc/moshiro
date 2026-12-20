#pragma once

#include "Moshiro/Diagnostics/TerminalColor.hpp"
#include "Moshiro/Driver/CommandLineOptions.hpp"

namespace Moshiro {

[[nodiscard]]
ColorMode ResolveDiagnosticColor(ColorPreference preference) noexcept;

} // namespace Moshiro

#pragma once

#include <cstdint>

namespace Moshiro {

enum class DiagnosticID : std::uint16_t {
    Invalid = 0,

#define MOSHIRO_DIAGNOSTIC(Name, Code, Severity, Message) Name = (Code),
#include "Moshiro/Diagnostics/DiagnosticDefinitions.def"
#undef MOSHIRO_DIAGNOSTIC
};

static_assert(sizeof(DiagnosticID) == 2);

} // namespace Moshiro

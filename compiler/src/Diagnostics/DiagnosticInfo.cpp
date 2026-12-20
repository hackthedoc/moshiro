#include "Moshiro/Diagnostics/DiagnosticInfo.hpp"

#include "Moshiro/Basic/Assert.hpp"
#include "Moshiro/Diagnostics/DiagnosticID.hpp"
#include "Moshiro/Diagnostics/DiagnosticSeverity.hpp"

namespace Moshiro {

[[nodiscard]]
DiagnosticInfo GetDiagnosticInfo(DiagnosticID id) noexcept {
    switch (id) {
    #define MOSHIRO_DIAGNOSTIC(Name, Code, Severity, Message) \
    case DiagnosticID::Name:                                  \
        return {id, DiagnosticSeverity::Severity, Message};

#include "Moshiro/Diagnostics/DiagnosticDefinitions.def"
#undef MOSHIRO_DIAGNOSTIC

    case DiagnosticID::Invalid:
        break;
    }

    MOSHIRO_UNREACHABLE("Unknown diagnostic identifier {}", static_cast<unsigned>(id));
}

} // namespace Moshiro

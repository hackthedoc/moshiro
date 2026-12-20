#include "Moshiro/Diagnostics/DiagnosticBuilder.hpp"

#include "Moshiro/Basic/Assert.hpp"
#include "Moshiro/Diagnostics/DiagnosticEngine.hpp"

#include <utility>

namespace Moshiro {


DiagnosticBuilder::DiagnosticBuilder(DiagnosticEngine& engine, DiagnosticID id, SourceLocation location)
    : engine(&engine)
    , diagnostic(std::in_place, id, location)
    {}

DiagnosticBuilder::DiagnosticBuilder(DiagnosticBuilder&& other) noexcept
    : engine(std::exchange(other.engine, nullptr))
    , diagnostic(std::move(other.diagnostic))
    {
    other.diagnostic.reset();
}

DiagnosticBuilder& DiagnosticBuilder::operator=(DiagnosticBuilder&& other) noexcept {
    if (this != &other) {
        engine = std::exchange(other.engine, nullptr);
        diagnostic = std::move(other.diagnostic);

        other.diagnostic.reset();
    }

    return *this;
}

Diagnostic& DiagnosticBuilder::GetDiagnostic() noexcept {
    if (!diagnostic) {
        MOSHIRO_UNREACHABLE("Attempted to reuse a consumed diagnostic builder");
    }

    return *diagnostic;
}

Diagnostic DiagnosticBuilder::Build() noexcept {
    Diagnostic result = std::move(GetDiagnostic());

    diagnostic.reset();
    engine = nullptr;

    return result;
}

void DiagnosticBuilder::Emit() {
    if (!engine) {
        MOSHIRO_UNREACHABLE("Cannot emit a diagnostic without an active diagnostic engine");
    }

    DiagnosticEngine* target = engine;

    target->Emit(Build());
}

} // namespace Moshiro

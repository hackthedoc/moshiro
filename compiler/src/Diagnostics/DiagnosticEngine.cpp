#include "Moshiro/Diagnostics/DiagnosticEngine.hpp"

#include "Moshiro/Diagnostics/DiagnosticConsumer.hpp"

#include <utility>

namespace Moshiro {

DiagnosticEngine::DiagnosticEngine(DiagnosticOptions options) noexcept : options(options) {}

DiagnosticBuilder DiagnosticEngine::Report(DiagnosticID id, SourceLocation location) {
    return DiagnosticBuilder{*this, id, location};
}

void DiagnosticEngine::Emit(Diagnostic diagnostic) {
    if (fatalError) {
        return;
    }

    Record(std::move(diagnostic));

    if (!fatalError && options.errorLimit != 0 && errorCount >= options.errorLimit) {
        Record(Diagnostic{DiagnosticID::TooManyErrors});
    }
}

void DiagnosticEngine::Record(Diagnostic diagnostic) {
    const DiagnosticSeverity severity = diagnostic.GetSeverity();

    diagnostics.push_back(std::move(diagnostic));

    switch (severity) {
    case DiagnosticSeverity::Note:
    case DiagnosticSeverity::Help:
        break;

    case DiagnosticSeverity::Warning:
        warningCount++;
        break;

    case DiagnosticSeverity::Error:
        errorCount++;
        break;

    case DiagnosticSeverity::Fatal:
        errorCount++;
        fatalError = true;
        break;
    }
}

void DiagnosticEngine::Dispatch(DiagnosticConsumer &consumer) const {
    consumer.ConsumeAll(GetDiagnostics());
}

void DiagnosticEngine::Clear() noexcept {
    diagnostics.clear();

    errorCount = 0;
    warningCount = 0;
    fatalError = false;
}

} // namespace Moshiro

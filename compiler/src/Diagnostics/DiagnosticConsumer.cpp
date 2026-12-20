#include "Moshiro/Diagnostics/DiagnosticConsumer.hpp"

namespace Moshiro {

void DiagnosticConsumer::ConsumeAll(std::span<const Diagnostic> diagnostics) {
    for (const auto& diagnostic : diagnostics) {
        Consume(diagnostic);
    }

    Flush();
}

void DiagnosticConsumer::Flush() {}

} // namespace Moshiro

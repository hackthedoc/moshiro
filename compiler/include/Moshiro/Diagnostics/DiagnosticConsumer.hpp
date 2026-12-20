#pragma once

#include "Moshiro/Diagnostics/Diagnostic.hpp"

#include <span>

namespace Moshiro {

class DiagnosticConsumer {
public:
    DiagnosticConsumer() = default;

    virtual ~DiagnosticConsumer() = default;

    DiagnosticConsumer(const DiagnosticConsumer&) = delete;
    DiagnosticConsumer& operator=(const DiagnosticConsumer&) = delete;

    DiagnosticConsumer(DiagnosticConsumer&&) = delete;
    DiagnosticConsumer& operator=(DiagnosticConsumer&&) = delete;

    void ConsumeAll(std::span<const Diagnostic> diagnostics);

    virtual void Consume(const Diagnostic& diagnostic) = 0;

    virtual void Flush();
};

} // namespace Moshiro

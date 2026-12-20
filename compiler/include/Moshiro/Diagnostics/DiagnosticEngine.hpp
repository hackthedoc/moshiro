#pragma once

#include "Moshiro/Basic/SourceLocation.hpp"
#include "Moshiro/Diagnostics/Diagnostic.hpp"
#include "Moshiro/Diagnostics/DiagnosticBuilder.hpp"
#include "Moshiro/Diagnostics/DiagnosticID.hpp"
#include "Moshiro/Diagnostics/DiagnosticOptions.hpp"

#include <cstddef>
#include <span>
#include <vector>

namespace Moshiro {

class DiagnosticConsumer;

class DiagnosticEngine {
public:
    explicit DiagnosticEngine(DiagnosticOptions options = {}) noexcept;

    ~DiagnosticEngine() = default;

    DiagnosticEngine(const DiagnosticEngine&) = delete;
    DiagnosticEngine& operator=(const DiagnosticEngine&) = delete;

    DiagnosticEngine(DiagnosticEngine&&) = delete;
    DiagnosticEngine& operator=(DiagnosticEngine&&) = delete;

    [[nodiscard]]
    DiagnosticBuilder Report(DiagnosticID id, SourceLocation location = {});

    void Emit(Diagnostic diagnostic);

    void Dispatch(DiagnosticConsumer& consumer) const;

    void Clear() noexcept;

    [[nodiscard]]
    bool HasErrors() const noexcept {
        return errorCount != 0;
    }

    [[nodiscard]]
    bool HasWarnings() const noexcept {
        return warningCount != 0;
    }

    [[nodiscard]]
    bool HasFatalError() const noexcept {
        return fatalError;
    }

    [[nodiscard]]
    std::size_t GetErrorCount() const noexcept {
        return errorCount;
    }

    [[nodiscard]]
    std::size_t GetWarningCount() const noexcept {
        return warningCount;
    }

    [[nodiscard]]
    std::size_t GetDiagnosticCount() const noexcept {
        return diagnostics.size();
    }

    [[nodiscard]]
    std::span<const Diagnostic> GetDiagnostics() const& noexcept {
        return diagnostics;
    }

    std::span<const Diagnostic> GetDiagnostics() const&& = delete;

    [[nodiscard]]
    DiagnosticOptions GetOptions() const noexcept {
        return options;
    }

private:
    void Record(Diagnostic diagnostic);

private:
    DiagnosticOptions options;

    std::vector<Diagnostic> diagnostics;

    std::size_t errorCount = 0;
    std::size_t warningCount = 0;

    bool fatalError = false;
};

} // namespace Moshiro

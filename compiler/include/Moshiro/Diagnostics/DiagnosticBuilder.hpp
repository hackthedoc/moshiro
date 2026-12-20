#pragma once

#include "Moshiro/Basic/SourceLocation.hpp"
#include "Moshiro/Basic/SourceRange.hpp"
#include "Moshiro/Diagnostics/Diagnostic.hpp"
#include "Moshiro/Diagnostics/DiagnosticID.hpp"
#include <format>
#include <optional>
#include <utility>

namespace Moshiro {

class DiagnosticEngine;

class [[nodiscard]] DiagnosticBuilder {
public:
    explicit DiagnosticBuilder(DiagnosticID id, SourceLocation location = {}) : diagnostic(std::in_place, id, location) {}

    ~DiagnosticBuilder() = default;

    DiagnosticBuilder(const DiagnosticBuilder&) = delete;
    DiagnosticBuilder& operator=(const DiagnosticBuilder&) = delete;

    DiagnosticBuilder(DiagnosticBuilder&& other) noexcept;
    DiagnosticBuilder& operator=(DiagnosticBuilder&& other) noexcept;

    template<typename... Args>
    DiagnosticBuilder& Message(std::format_string<Args...> fmt, Args&&... args) {
        GetDiagnostic().SetMessage(std::format(fmt, std::forward<Args>(args)...));
        return *this;
    }

    DiagnosticBuilder& Primary(SourceRange range) {
        GetDiagnostic().SetPrimaryLabel(range);
        return *this;
    }

    template<typename... Args>
    DiagnosticBuilder& Primary(SourceRange range, std::format_string<Args...> fmt, Args&&... args) {
        GetDiagnostic().SetPrimaryLabel(range, std::format(fmt, std::forward<Args>(args)...));
        return *this;
    }

    DiagnosticBuilder& Secondary(SourceRange range) {
        GetDiagnostic().AddSecondaryLabel(range);
        return *this;
    }

    template<typename... Args>
    DiagnosticBuilder& Secondary(SourceRange range, std::format_string<Args...> fmt, Args&&... args) {
        GetDiagnostic().AddSecondaryLabel(range, std::format(fmt, std::forward<Args>(args)...));
        return *this;
    }

    template<typename... Args>
    DiagnosticBuilder& Note(std::format_string<Args...> fmt, Args&&... args) {
        GetDiagnostic().AddNote(std::format(fmt, std::forward<Args>(args)...));
        return *this;
    }

    template<typename... Args>
    DiagnosticBuilder& Help(std::format_string<Args...> fmt, Args&&... args) {
        GetDiagnostic().AddHelp(std::format(fmt, std::forward<Args>(args)...));
        return *this;
    }

    [[nodiscard]]
    bool IsActive() const noexcept {
        return diagnostic.has_value();
    }

    [[nodiscard]]
    Diagnostic Build() noexcept;

    void Emit();

private:
    friend class DiagnosticEngine;

    DiagnosticBuilder(DiagnosticEngine& engine, DiagnosticID id, SourceLocation location);

    [[nodiscard]]
    Diagnostic& GetDiagnostic() noexcept;

private:
    DiagnosticEngine* engine = nullptr;
    std::optional<Diagnostic> diagnostic;
};

} // namespace Moshiro

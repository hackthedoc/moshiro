#pragma once

#include "Moshiro/Basic/SourceLocation.hpp"
#include "Moshiro/Basic/SourceRange.hpp"
#include "Moshiro/Diagnostics/DiagnosticID.hpp"
#include "Moshiro/Diagnostics/DiagnosticSeverity.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Moshiro {

struct DiagnosticLabel {
    SourceRange range;
    std::string message;
};

enum class DiagnosticRemarkKind : std::uint8_t {
    Note,
    Help,
};

struct DiagnosticRemark {
    DiagnosticRemarkKind kind;
    std::string message;
};

class Diagnostic {
public:
    explicit Diagnostic(DiagnosticID id, SourceLocation location = {});

    [[nodiscard]]
    DiagnosticID GetID() const noexcept {
        return id;
    }

    [[nodiscard]]
    DiagnosticSeverity GetSeverity() const noexcept {
        return severity;
    }

    [[nodiscard]]
    SourceLocation GetLocation() const noexcept {
        return location;
    }

    [[nodiscard]]
    std::string_view GetMessage() const & noexcept {
        return message;
    }

    std::string_view GetMessage() const && = delete;

    [[nodiscard]]
    bool HasLocation() const noexcept {
        return location.IsValid();
    }

    [[nodiscard]]
    bool IsError() const noexcept {
        return Moshiro::IsError(severity);
    }

    [[nodiscard]]
    bool IsFatal() const noexcept {
        return Moshiro::IsFatal(severity);
    }

    [[nodiscard]]
    const std::optional<DiagnosticLabel>& GetPrimaryLabel() const & noexcept {
        return primaryLabel;
    }

    const std::optional<DiagnosticLabel>& GetPrimaryLabel() const && = delete;

    [[nodiscard]]
    std::span<const DiagnosticLabel> GetSecondaryLabels() const & noexcept {
        return secondaryLabels;
    }

    std::span<const DiagnosticLabel> GetSecondaryLabels() const && = delete;

    [[nodiscard]]
    std::span<const DiagnosticRemark> GetRemarks() const & noexcept {
        return remarks;
    }

    std::span<const DiagnosticRemark> GetRemarks() const && = delete;

    void SetMessage(std::string message);

    void SetPrimaryLabel(SourceRange range, std::string message = {});

    void AddSecondaryLabel(SourceRange range, std::string message = {});

    void AddNote(std::string message);

    void AddHelp(std::string message);

private:
    DiagnosticID id;
    DiagnosticSeverity severity;
    SourceLocation location;

    std::string message;

    std::optional<DiagnosticLabel> primaryLabel;
    std::vector<DiagnosticLabel> secondaryLabels;
    std::vector<DiagnosticRemark> remarks;
};

} // namespace Moshiro

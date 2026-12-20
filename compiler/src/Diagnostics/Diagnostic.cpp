#include "Moshiro/Diagnostics/Diagnostic.hpp"

#include "Moshiro/Basic/Assert.hpp"
#include "Moshiro/Diagnostics/DiagnosticInfo.hpp"

#include <utility>

namespace Moshiro {

Diagnostic::Diagnostic(DiagnosticID id, SourceLocation location) : id(id), location(location) {
    const auto info = GetDiagnosticInfo(id);
    severity = info.severity;
    message = info.message;
}

void Diagnostic::SetMessage(std::string message) {
    this->message = std::move(message);
}

void Diagnostic::SetPrimaryLabel(SourceRange range, std::string message) {
    MOSHIRO_ASSERT(range.IsValid(), "Invalid primary diagnostic range");

    primaryLabel.emplace(DiagnosticLabel{
        range,
        std::move(message)
    });

    if (!location.IsValid()) {
        location = range.GetBegin();
    }
}

void Diagnostic::AddSecondaryLabel(SourceRange range, std::string message) {
    MOSHIRO_ASSERT(range.IsValid(), "Invalid secondary diagnostic range");

    secondaryLabels.push_back(DiagnosticLabel{
        range,
        std::move(message)
    });
}

void Diagnostic::AddNote(std::string message) {
    remarks.push_back(DiagnosticRemark{
        DiagnosticRemarkKind::Note,
        std::move(message)
    });
}

void Diagnostic::AddHelp(std::string message) {
    remarks.push_back(DiagnosticRemark{
        DiagnosticRemarkKind::Help,
        std::move(message)
    });
}

} // namespace Moshiro

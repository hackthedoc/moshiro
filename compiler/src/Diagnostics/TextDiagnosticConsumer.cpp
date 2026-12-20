#include "Moshiro/Diagnostics/TextDiagnosticConsumer.hpp"

#include "Moshiro/Basic/Assert.hpp"
#include "Moshiro/Basic/SourceManager.hpp"
#include "Moshiro/Diagnostics/SourceRenderer.hpp"

#include <cstdint>
#include <format>
#include <ostream>
#include <string_view>

namespace Moshiro {

namespace {

[[nodiscard]]
constexpr char GetCodePrefix(DiagnosticSeverity severity) noexcept {
    switch (severity) {
    case DiagnosticSeverity::Note:
        return 'N';

    case DiagnosticSeverity::Help:
        return 'H';

    case DiagnosticSeverity::Warning:
        return 'W';

    case DiagnosticSeverity::Error:
    case DiagnosticSeverity::Fatal:
        return 'E';
    }

    MOSHIRO_UNREACHABLE("Unknown diagnostic severity");
}

[[nodiscard]]
constexpr std::string_view GetRemarkName(DiagnosticRemarkKind kind) noexcept {
    switch (kind) {
    case DiagnosticRemarkKind::Note:
        return "note";

    case DiagnosticRemarkKind::Help:
        return "help";
    }

    MOSHIRO_UNREACHABLE("Unknown diagnostic remark kind");
}

} // namespace

TextDiagnosticConsumer::TextDiagnosticConsumer(const SourceManager& sources, std::ostream& output, ColorMode colorMode) noexcept
    : sources(sources)
    , output(output)
    , colorMode(colorMode)
    {}

void TextDiagnosticConsumer::Consume(const Diagnostic& diagnostic) {
    RenderHeader(diagnostic);
    RenderLocation(diagnostic);

    SourceRenderer renderer{sources, output, colorMode};
    renderer.Render(diagnostic);

    RenderRemarks(diagnostic);

    output << '\n';
}

void TextDiagnosticConsumer::Flush() {
    output.flush();
}

void TextDiagnosticConsumer::RenderHeader(const Diagnostic& diagnostic) {
    const auto severity = diagnostic.GetSeverity();
    const auto code = static_cast<std::uint16_t>(diagnostic.GetID());

    output << Color(ansi::GetColor(severity));

    output << std::format("{}[{}{:04}]", ToString(severity),GetCodePrefix(severity), code);

    output << Reset() << ": " << diagnostic.GetMessage() << '\n';
}

void TextDiagnosticConsumer::RenderLocation(const Diagnostic& diagnostic) {
    if (!diagnostic.HasLocation()) {
        return;
    }

    const auto location = diagnostic.GetLocation();

    const auto name = sources.GetName(location.GetFileID());
    const auto position = sources.GetPosition(location);

    if (!name || !position) {
        return;
    }

    output << Color(ansi::Cyan) << "  --> " << Reset();
    output << std::format("{}:{}:{}\n", *name, position->line, position->column);
}

void TextDiagnosticConsumer::RenderRemarks(const Diagnostic& diagnostic) {
    for (const auto& remark : diagnostic.GetRemarks()) {
        const auto color = remark.kind == DiagnosticRemarkKind::Help
            ? ansi::Green
            : ansi::Cyan;

        output << "   = "
               << Color(color)
               << GetRemarkName(remark.kind)
               << Reset()
               << ": "
               << remark.message
               << '\n';
    }
}

} // namespace Moshiro

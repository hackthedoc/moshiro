#pragma once

#include "Moshiro/Diagnostics/Diagnostic.hpp"
#include "Moshiro/Diagnostics/DiagnosticConsumer.hpp"
#include "Moshiro/Diagnostics/TerminalColor.hpp"

#include <iosfwd>
#include <string_view>

namespace Moshiro {

class SourceManager;

class TextDiagnosticConsumer final : public DiagnosticConsumer {
public:
    TextDiagnosticConsumer(const SourceManager& sources, std::ostream& output, ColorMode colorMode = ColorMode::Never) noexcept;

    void Consume(const Diagnostic& diagnostic) override;

    void Flush() override;

private:
    void RenderHeader(const Diagnostic& diagnostic);

    void RenderLocation(const Diagnostic& diagnostic);

    void RenderRemarks(const Diagnostic& diagnostic);

    [[nodiscard]]
    std::string_view Color(std::string_view color) const noexcept {
        return colorMode == ColorMode::Always
            ? color
            : std::string_view{};
    }

    [[nodiscard]]
    std::string_view Reset() const noexcept {
        return Color(ansi::Reset);
    }

private:
    const SourceManager& sources;
    std::ostream& output;
    ColorMode colorMode;
};

} // namespace Moshiro

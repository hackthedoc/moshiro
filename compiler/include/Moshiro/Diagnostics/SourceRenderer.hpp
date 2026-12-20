#pragma once

#include "Moshiro/Diagnostics/TerminalColor.hpp"

#include <iosfwd>

namespace Moshiro {

class Diagnostic;
class SourceManager;

class SourceRenderer {
public:
    SourceRenderer(const SourceManager& sources, std::ostream& output, ColorMode colorMode = ColorMode::Never) noexcept;

    void Render(const Diagnostic& diagnostic) const;

private:
    const SourceManager& sources;
    std::ostream& output;
    ColorMode colorMode;
};

} // namespace Moshiro

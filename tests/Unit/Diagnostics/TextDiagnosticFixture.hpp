#pragma once

#include <Moshiro/Basic/SourceManager.hpp>
#include <Moshiro/Diagnostics/DiagnosticEngine.hpp>
#include <Moshiro/Diagnostics/TextDiagnosticConsumer.hpp>

#include <sstream>
#include <string>

namespace Moshiro::Test {

struct TextDiagnosticFixture {
    SourceManager sources;
    DiagnosticEngine engine;

    std::ostringstream output;

    TextDiagnosticConsumer consumer{sources, output};

    [[nodiscard]]
    std::string Render() {
        output.str("");
        output.clear();

        engine.Dispatch(consumer);

        return output.str();
    }
};

} // namespace Moshiro::Test

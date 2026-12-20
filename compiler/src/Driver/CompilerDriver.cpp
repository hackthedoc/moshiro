#include "Moshiro/Driver/CompilerDriver.hpp"

#include "Moshiro/Basic/SourceManager.hpp"
#include "Moshiro/Basic/Version.hpp"
#include "Moshiro/Diagnostics/DiagnosticEngine.hpp"
#include "Moshiro/Diagnostics/DiagnosticOptions.hpp"
#include "Moshiro/Diagnostics/TextDiagnosticConsumer.hpp"
#include "Moshiro/Driver/Terminal.hpp"
#include "Moshiro/Frontend/SourceLoader.hpp"

#include <cstdlib>
#include <iostream>
#include <ostream>

namespace Moshiro {

CompilerDriver::CompilerDriver(std::ostream& output, std::ostream& errors) noexcept
    : output(output), errors(errors) {}

int CompilerDriver::Run(const CommandLineOptions& options) {
    switch (options.action) {
    case CompilerAction::Help:
        PrintHelp();
        return EXIT_SUCCESS;

    case CompilerAction::Version:
        PrintVersion();
        return EXIT_SUCCESS;

    case CompilerAction::Check:
        return Check(options);
    }

    return EXIT_FAILURE;
}

void CompilerDriver::PrintHelp() const {
    output << R"(Moshiro Compiler

Usage:
  moshc [options] <files...>

General options:
  -h, --help            Display this help message
  -v, --version         Display compiler version

Compilation options:
  --check               Validate source files

Diagnostic options:
  --color=<mode>        Set diagnostic color mode
                        Values: auto, always, never
                        Default: auto
  --error-limit=<n>     Maximum number of errors
                        Default: 20 (0 means unlimited)

Other options:
  --                    Treat remaining arguments as filenames
)";
}

void CompilerDriver::PrintVersion() const {
    output << "Moshiro Compiler " << GetVersion() << '\n';
}

int CompilerDriver::Check(const CommandLineOptions& options) {
    if (options.inputFiles.empty()) {
        errors << "moshc: error: no input files\n";
        return  EXIT_FAILURE;
    }

    SourceManager sources;

    DiagnosticOptions diagnosticOptions{options.errorLimit};
    DiagnosticEngine diagnostics{diagnosticOptions};

    const auto color = options.color == ColorPreference::Auto && &errors != &std::cerr
        ? ColorMode::Never
        : ResolveDiagnosticColor(options.color);

    TextDiagnosticConsumer consumer{sources, errors, color};

    SourceLoader loader{sources, diagnostics};

    for (const auto& path : options.inputFiles) {
        if (diagnostics.HasFatalError()) {
            break;
        }

        const auto file = loader.LoadFile(path);

        if (!file) {
            continue;
        }

        // TODO: lexical analysis
    }

    diagnostics.Dispatch(consumer);

    return diagnostics.HasErrors() ? EXIT_FAILURE : EXIT_SUCCESS;
}

} // namespace Moshiro

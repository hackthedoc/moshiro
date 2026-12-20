#include <Moshiro/Basic/SourceManager.hpp>
#include <Moshiro/Diagnostics/DiagnosticEngine.hpp>
#include <Moshiro/Diagnostics/TerminalColor.hpp>
#include <Moshiro/Diagnostics/TextDiagnosticConsumer.hpp>

#include <doctest/doctest.h>

#include <sstream>
#include <string>

namespace Moshiro {

TEST_SUITE("Diagnostics.TerminalColor") {
    TEST_CASE("Colors are disabled by default") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        engine.Report(DiagnosticID::InvalidUTF8).Emit();
        engine.Dispatch(consumer);

        CHECK_FALSE(output.str().contains('\x1B'));
    }

    TEST_CASE("Errors use red") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{
            sources, output, ColorMode::Always
        };

        engine.Report(DiagnosticID::InvalidUTF8).Emit();
        engine.Dispatch(consumer);

        CHECK(output.str() ==
            "\x1B[91merror[E0010]\x1B[0m: invalid UTF-8 sequence\n"
            "\n");
    }

    TEST_CASE("Fatal diagnostics use bold red") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{
            sources, output, ColorMode::Always
        };

        engine.Report(DiagnosticID::TooManyFiles).Emit();
        engine.Dispatch(consumer);

        CHECK(output.str().contains(ansi::BoldRed));
    }

    TEST_CASE("Notes and help use distinct colors") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{
            sources, output, ColorMode::Always
        };

        engine.Report(DiagnosticID::InvalidUTF8)
            .Note("Invalid encoding")
            .Help("Use UTF-8")
            .Emit();

        engine.Dispatch(consumer);

        CHECK(output.str().contains("\x1B[96mnote\x1B[0m"));
        CHECK(output.str().contains("\x1B[92mhelp\x1B[0m"));
    }

    TEST_CASE("Primary annotations use the diagnostic color") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{
            sources, output, ColorMode::Always
        };

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 5};

        engine.Report(DiagnosticID::UnexpectedCharacter)
            .Primary(range, "invalid")
            .Emit();

        engine.Dispatch(consumer);

        CHECK(output.str().contains(
            "\x1B[91m^~~~~ invalid\x1B[0m"
        ));
    }
}

static_assert(ansi::GetColor(DiagnosticSeverity::Error) == ansi::Red);
static_assert(ansi::GetColor(DiagnosticSeverity::Warning) == ansi::Yellow);
static_assert(ansi::GetColor(DiagnosticSeverity::Note) == ansi::Cyan);
static_assert(ansi::GetColor(DiagnosticSeverity::Help) == ansi::Green);
static_assert(ansi::GetColor(DiagnosticSeverity::Fatal) == ansi::BoldRed);

} // namespace Moshiro


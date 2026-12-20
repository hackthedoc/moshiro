#include <Moshiro/Basic/SourceManager.hpp>
#include <Moshiro/Diagnostics/DiagnosticEngine.hpp>
#include <Moshiro/Diagnostics/TextDiagnosticConsumer.hpp>

#include <doctest/doctest.h>
#include <sstream>
#include <string>
#include <type_traits>

namespace Moshiro {

TEST_SUITE("Diagnostics.TextDiagnosticConsumer") {
    TEST_CASE("Empty engine produces no output") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        engine.Dispatch(consumer);

        CHECK(output.str().empty());
    }

    TEST_CASE("Diagnostic header is rendered correctly") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        engine.Report(DiagnosticID::InvalidUTF8).Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "error[E0010]: invalid UTF-8 sequence\n"
                 "\n");
    }

    TEST_CASE("Diagnostic identifiers are zero padded") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        engine.Report(DiagnosticID::FileOpenFailed).Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "error[E0001]: unable to open source file\n"
                 "\n");
    }

    TEST_CASE("Fatal diagnostics are rendered correctly") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        engine.Report(DiagnosticID::TooManyFiles).Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "fatal[E0005]: maximum number of source files exceeded\n"
                 "\n");
    }

    TEST_CASE("Custom diagnostic messages are rendered") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        engine.Report(DiagnosticID::FileOpenFailed).Message("Cannot open '{}'", "main.mosh").Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "error[E0001]: Cannot open 'main.mosh'\n"
                 "\n");
    }

    TEST_CASE("Source locations are rendered correctly") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        auto file = sources.AddBuffer("main.mosh", "Hello\nWorld");

        REQUIRE(file.has_value());

        engine.Report(DiagnosticID::UnexpectedCharacter, SourceLocation{*file, 6}).Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:2:1\n"
                 "\n");
    }

    TEST_CASE("CRLF source locations are rendered correctly") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        auto file = sources.AddBuffer("main.mosh", "Hello\r\nWorld");

        REQUIRE(file.has_value());

        engine.Report(DiagnosticID::UnexpectedCharacter, SourceLocation{*file, 7}).Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:2:1\n"
                 "\n");
    }

    TEST_CASE("EOF locations are rendered correctly") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        engine.Report(DiagnosticID::UnterminatedStringLiteral, SourceLocation{*file, 5}).Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "error[E0106]: unterminated string literal\n"
                 "  --> main.mosh:1:6\n"
                 "\n");
    }

    TEST_CASE("Unresolved source locations are omitted") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        engine.Report(DiagnosticID::InvalidUTF8, SourceLocation{*file, 100}).Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "error[E0010]: invalid UTF-8 sequence\n"
                 "\n");
    }

    TEST_CASE("Notes and help preserve their order") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        engine.Report(DiagnosticID::InvalidUTF8)
            .Note("Invalid encoding")
            .Help("Save the file as UTF-8")
            .Note("Additional information")
            .Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "error[E0010]: invalid UTF-8 sequence\n"
                 "   = note: Invalid encoding\n"
                 "   = help: Save the file as UTF-8\n"
                 "   = note: Additional information\n"
                 "\n");
    }

    TEST_CASE("Multiple diagnostics are separated by an empty line") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        engine.Report(DiagnosticID::InvalidUTF8).Emit();
        engine.Report(DiagnosticID::UnexpectedCharacter).Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "error[E0010]: invalid UTF-8 sequence\n"
                 "\n"
                 "error[E0100]: unexpected character\n"
                 "\n");
    }

    TEST_CASE("Complete diagnostic is rendered correctly") {
        SourceManager sources;
        DiagnosticEngine engine;

        std::ostringstream output;

        TextDiagnosticConsumer consumer{sources, output};

        auto file = sources.AddBuffer("main.mosh", "Main() {\n"
                                                   "    health := 0b102\n"
                                                   "}\n");

        REQUIRE(file.has_value());

        SourceLocation location{*file, 27};

        engine.Report(DiagnosticID::InvalidBinaryDigit, location)
            .Note("Binary literals represent base-2 numbers")
            .Help("Use only '0' and '1'")
            .Emit();

        engine.Dispatch(consumer);

        CHECK(output.str()
              == "error[E0103]: invalid digit in binary literal\n"
                 "  --> main.mosh:2:19\n"
                 "   = note: Binary literals represent base-2 numbers\n"
                 "   = help: Use only '0' and '1'\n"
                 "\n");
    }
}

static_assert(std::is_base_of_v<DiagnosticConsumer, TextDiagnosticConsumer>);

static_assert(!std::is_abstract_v<TextDiagnosticConsumer>);

} // namespace Moshiro

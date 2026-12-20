#include "TextDiagnosticFixture.hpp"

#include <doctest/doctest.h>
#include <string>


namespace Moshiro {

TEST_SUITE("Diagnostics.MultilineHighlight") {
    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Range spanning two complete lines") {
        auto file = sources.AddBuffer("main.mosh", "abc\ndef");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 7};

        engine.Report(DiagnosticID::UnterminatedBlockComment)
            .Primary(range, "missing delimiter")
            .Emit();

        CHECK(Render()
              == "error[E0101]: unterminated block comment\n"
                 "  --> main.mosh:1:1\n"
                 "   |\n"
                 " 1 | abc\n"
                 "   | ^~~\n"
                 "   |\n"
                 " 2 | def\n"
                 "   | ^~~ missing delimiter\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Partial first and last lines") {
        auto file = sources.AddBuffer("main.mosh", "abc\ndef\nghi");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 1}, 9};

        engine.Report(DiagnosticID::UnterminatedBlockComment).Primary(range, "end").Emit();

        CHECK(Render()
              == "error[E0101]: unterminated block comment\n"
                 "  --> main.mosh:1:2\n"
                 "   |\n"
                 " 1 | abc\n"
                 "   |  ^~\n"
                 "   |\n"
                 " 2 | def\n"
                 "   | ^~~\n"
                 "   |\n"
                 " 3 | ghi\n"
                 "   | ^~ end\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(
        Test::TextDiagnosticFixture, "Range ending at the next line excludes that line") {
        auto file = sources.AddBuffer("main.mosh", "Hello\nWorld");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 6};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range).Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:1\n"
                 "   |\n"
                 " 1 | Hello\n"
                 "   | ^~~~~\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Multiline CRLF ranges preserve alignment") {
        auto file = sources.AddBuffer("main.mosh", "abc\r\ndef");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 8};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range).Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:1\n"
                 "   |\n"
                 " 1 | abc\n"
                 "   | ^~~\n"
                 "   |\n"
                 " 2 | def\n"
                 "   | ^~~\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(
        Test::TextDiagnosticFixture, "Multiline ranges preserve empty intermediate lines") {
        auto file = sources.AddBuffer("main.mosh", "abc\n\ndef");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 8};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range).Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:1\n"
                 "   |\n"
                 " 1 | abc\n"
                 "   | ^~~\n"
                 "   |\n"
                 " 2 | \n"
                 "   | ^\n"
                 "   |\n"
                 " 3 | def\n"
                 "   | ^~~\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(
        Test::TextDiagnosticFixture, "Multiline secondary annotations use secondary markers") {
        auto file = sources.AddBuffer("main.mosh", "abc\ndef");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 7};

        engine.Report(DiagnosticID::UnexpectedCharacter, SourceLocation{*file, 0})
            .Secondary(range, "related text")
            .Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:1\n"
                 "   |\n"
                 " 1 | abc\n"
                 "   | ---\n"
                 "   |\n"
                 " 2 | def\n"
                 "   | --- related text\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Large ranges omit intermediate lines") {
        std::string text;

        for (int i = 0; i < 10; ++i) {
            text += "abc\n";
        }

        auto file = sources.AddBuffer("main.mosh", text);

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, static_cast<std::uint32_t>(text.size())};

        engine.Report(DiagnosticID::UnterminatedBlockComment)
            .Primary(range, "missing delimiter")
            .Emit();

        const auto result = Render();

        CHECK(result.contains("4 lines omitted"));

        CHECK(result.contains("  1 | abc"));
        CHECK(result.contains("  2 | abc"));
        CHECK(result.contains("  3 | abc"));

        CHECK_FALSE(result.contains("  4 | abc"));
        CHECK_FALSE(result.contains("  7 | abc"));

        CHECK(result.contains("  8 | abc"));
        CHECK(result.contains("  9 | abc"));
        CHECK(result.contains(" 10 | abc"));

        CHECK(result.contains("^~~ missing delimiter"));
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Single omitted line uses singular wording") {
        auto file = sources.AddBuffer("main.mosh", "a\nb\nc\nd\ne\nf\ng");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 13};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range).Emit();

        const auto result = Render();

        CHECK(result.contains("1 line omitted"));
        CHECK_FALSE(result.contains("1 lines omitted"));
    }

    TEST_CASE_FIXTURE(
        Test::TextDiagnosticFixture, "Empty range at the beginning of a line remains visible") {
        auto file = sources.AddBuffer("main.mosh", "abc\ndef");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 4}, 0};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range, "insert here").Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:2:1\n"
                 "   |\n"
                 " 2 | def\n"
                 "   | ^ insert here\n"
                 "   |\n"
                 "\n");
    }
}

} // namespace Moshiro

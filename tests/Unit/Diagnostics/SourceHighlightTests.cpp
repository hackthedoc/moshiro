#include "TextDiagnosticFixture.hpp"

#include <doctest/doctest.h>
#include <string>

namespace Moshiro {

TEST_SUITE("Diagnostics.SourceHighlight") {
    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Single character highlight") {
        auto file = sources.AddBuffer("main.mosh", "0b102");

        REQUIRE(file.has_value());

        SourceLocation location{*file, 4};
        SourceRange range{location, 1};

        engine.Report(DiagnosticID::InvalidBinaryDigit, location)
            .Primary(range, "invalid digit")
            .Emit();

        CHECK(Render()
              == "error[E0103]: invalid digit in binary literal\n"
                 "  --> main.mosh:1:5\n"
                 "   |\n"
                 " 1 | 0b102\n"
                 "   |     ^ invalid digit\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Multiple character highlight") {
        auto file = sources.AddBuffer("main.mosh", "Hello World");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 6}, 5};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range, "unexpected text").Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:7\n"
                 "   |\n"
                 " 1 | Hello World\n"
                 "   |       ^~~~~ unexpected text\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Entire line highlight") {
        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 5};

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

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Empty range at EOF") {
        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 5}, 0};

        engine.Report(DiagnosticID::UnterminatedStringLiteral)
            .Primary(range, "expected closing quote")
            .Emit();

        CHECK(Render()
              == "error[E0106]: unterminated string literal\n"
                 "  --> main.mosh:1:6\n"
                 "   |\n"
                 " 1 | Hello\n"
                 "   |      ^ expected closing quote\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Empty source highlight") {
        auto file = sources.AddBuffer("empty.mosh", "");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 0};

        engine.Report(DiagnosticID::UnexpectedCharacter)
            .Primary(range, "expected expression")
            .Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> empty.mosh:1:1\n"
                 "   |\n"
                 " 1 | \n"
                 "   | ^ expected expression\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Leading tabs are expanded") {
        auto file = sources.AddBuffer("main.mosh", "\tHello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 1}, 5};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range).Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:2\n"
                 "   |\n"
                 " 1 |     Hello\n"
                 "   |     ^~~~~\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Tabs respect tab stops") {
        auto file = sources.AddBuffer("main.mosh", "a\txyz");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 2}, 3};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range).Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:3\n"
                 "   |\n"
                 " 1 | a   xyz\n"
                 "   |     ^~~\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Highlighted tabs expand correctly") {
        auto file = sources.AddBuffer("main.mosh", "\tHello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 1};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range).Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:1\n"
                 "   |\n"
                 " 1 |     Hello\n"
                 "   | ^~~~\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Invalid bytes are escaped") {
        auto file = sources.AddBuffer("main.mosh", "\xFF");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 1};

        engine.Report(DiagnosticID::InvalidUTF8).Primary(range).Emit();

        CHECK(Render()
              == "error[E0010]: invalid UTF-8 sequence\n"
                 "  --> main.mosh:1:1\n"
                 "   |\n"
                 " 1 | \\xFF\n"
                 "   | ^~~~\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "CRLF lines are highlighted correctly") {
        auto file = sources.AddBuffer("main.mosh", "Hello\r\nWorld");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 7}, 5};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range).Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:2:1\n"
                 "   |\n"
                 " 2 | World\n"
                 "   | ^~~~~\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Gutter adapts to larger line numbers") {
        std::string source(127, '\n');
        source += "Hello";

        auto file = sources.AddBuffer("main.mosh", source);

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 127}, 5};

        engine.Report(DiagnosticID::UnexpectedCharacter).Primary(range).Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:128:1\n"
                 "     |\n"
                 " 128 | Hello\n"
                 "     | ^~~~~\n"
                 "     |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Highlight precedes diagnostic remarks") {
        auto file = sources.AddBuffer("main.mosh", "0b102");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 4}, 1};

        engine.Report(DiagnosticID::InvalidBinaryDigit)
            .Primary(range, "invalid digit")
            .Help("Use only '0' and '1'")
            .Emit();

        CHECK(Render()
              == "error[E0103]: invalid digit in binary literal\n"
                 "  --> main.mosh:1:5\n"
                 "   |\n"
                 " 1 | 0b102\n"
                 "   |     ^ invalid digit\n"
                 "   |\n"
                 "   = help: Use only '0' and '1'\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Multiple annotations share a source line") {
        auto file = sources.AddBuffer("main.mosh", "Hello World");

        REQUIRE(file.has_value());

        SourceRange first{SourceLocation{*file, 0}, 5};
        SourceRange second{SourceLocation{*file, 6}, 5};

        engine.Report(DiagnosticID::UnexpectedCharacter)
            .Primary(second, "second word")
            .Secondary(first, "first word")
            .Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:7\n"
                 "   |\n"
                 " 1 | Hello World\n"
                 "   | ----- first word\n"
                 "   |       ^~~~~ second word\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Annotations are sorted by line number") {
        auto file = sources.AddBuffer("main.mosh", "First\nSecond");

        REQUIRE(file.has_value());

        SourceRange first{SourceLocation{*file, 0}, 5};
        SourceRange second{SourceLocation{*file, 6}, 6};

        engine.Report(DiagnosticID::UnexpectedCharacter)
            .Primary(second, "current")
            .Secondary(first, "previous")
            .Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:2:1\n"
                 "   |\n"
                 " 1 | First\n"
                 "   | ----- previous\n"
                 "   |\n"
                 " 2 | Second\n"
                 "   | ^~~~~~ current\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Primary source file is rendered first") {
        auto first = sources.AddBuffer("first.mosh", "Hello");
        auto second = sources.AddBuffer("second.mosh", "World");

        REQUIRE(first.has_value());
        REQUIRE(second.has_value());

        SourceRange original{SourceLocation{*first, 0}, 5};
        SourceRange current{SourceLocation{*second, 0}, 5};

        engine.Report(DiagnosticID::UnexpectedCharacter)
            .Primary(current, "current")
            .Secondary(original, "original")
            .Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> second.mosh:1:1\n"
                 "   |\n"
                 " 1 | World\n"
                 "   | ^~~~~ current\n"
                 "   |\n"
                 "  ::: first.mosh:1:1\n"
                 "   |\n"
                 " 1 | Hello\n"
                 "   | ----- original\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(
        Test::TextDiagnosticFixture, "Overlapping annotations remain independently visible") {
        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange outer{SourceLocation{*file, 0}, 5};
        SourceRange inner{SourceLocation{*file, 1}, 3};

        engine.Report(DiagnosticID::UnexpectedCharacter)
            .Primary(inner, "inner")
            .Secondary(outer, "outer")
            .Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:2\n"
                 "   |\n"
                 " 1 | Hello\n"
                 "   | ----- outer\n"
                 "   |  ^~~ inner\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(
        Test::TextDiagnosticFixture, "Primary annotations take precedence at identical positions") {
        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 5};

        engine.Report(DiagnosticID::UnexpectedCharacter)
            .Secondary(range, "secondary")
            .Primary(range, "primary")
            .Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:1\n"
                 "   |\n"
                 " 1 | Hello\n"
                 "   | ^~~~~ primary\n"
                 "   | ----- secondary\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(
        Test::TextDiagnosticFixture, "Secondary annotations can exist without a primary location") {
        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 5};

        engine.Report(DiagnosticID::UnexpectedCharacter).Secondary(range, "related source").Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  ::: main.mosh:1:1\n"
                 "   |\n"
                 " 1 | Hello\n"
                 "   | ----- related source\n"
                 "   |\n"
                 "\n");
    }

    TEST_CASE_FIXTURE(Test::TextDiagnosticFixture, "Empty secondary ranges remain visible") {
        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 5}, 0};

        engine.Report(DiagnosticID::UnexpectedCharacter, SourceLocation{*file, 5})
            .Secondary(range, "insertion point")
            .Emit();

        CHECK(Render()
              == "error[E0100]: unexpected character\n"
                 "  --> main.mosh:1:6\n"
                 "   |\n"
                 " 1 | Hello\n"
                 "   |      - insertion point\n"
                 "   |\n"
                 "\n");
    }
}

} // namespace Moshiro

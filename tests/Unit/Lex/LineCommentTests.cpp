#include "LexerFixture.hpp"

#include <doctest/doctest.h>
#include <string>

namespace Moshiro {

TEST_SUITE("Lex.LineComment") {
    TEST_CASE_FIXTURE(LexerFixture, "Empty line comment is consumed") {
        auto lexer = CreateLexer("//");

        CheckEOF(lexer.NextToken(), 2, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line comment extends to EOF") {
        auto lexer = CreateLexer("// Hello");

        CheckEOF(lexer.NextToken(), 8, TokenFlags::LeadingSpace);

        CHECK(lexer.GetOffset() == 8);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line comment preserves LF") {
        auto lexer = CreateLexer("// Hello\n");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 9, flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line comment preserves CRLF") {
        auto lexer = CreateLexer("// Hello\r\n");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 10, flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Empty line comment preserves its line ending") {
        auto lexer = CreateLexer("//\n");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 3, flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Consecutive line comments are consumed") {
        auto lexer = CreateLexer("// A\n// B\n// C");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 14, flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line comments consume otherwise invalid characters") {
        const std::string source = "// # # #";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line comments support Unicode text") {
        const std::string source = "// \xF0\x9F\x8D\x84";

        auto lexer = CreateLexer(source);

        CheckEOF(lexer.NextToken(), 7, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unicode comment contents preserve byte offsets") {
        const std::string source = "// \xF0\x9F\x8D\x84\n#";

        auto lexer = CreateLexer(source);

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 8, flags);

        CheckEOF(lexer.NextToken(), 9);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comment delimiters inside line comments are ignored") {
        const std::string source = "// /* unterminated";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Closing block delimiters inside line comments are ignored") {
        const std::string source = "// */";

        auto lexer = CreateLexer(source);

        CheckEOF(lexer.NextToken(), 5, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Additional line comment delimiters are ignored") {
        const std::string source = "// first // second // third";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Quotation marks inside line comments are ignored") {
        const std::string source = R"(// "unterminated string)";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line comments stop before the following token") {
        auto lexer = CreateLexer("// Hello\n#");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 9, flags);

        CheckEOF(lexer.NextToken(), 10);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line comments preserve separation between tokens") {
        auto lexer = CreateLexer("#// Test\n#");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 0);

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 9, flags);

        CheckEOF(lexer.NextToken(), 10);

        CHECK(diagnostics.GetErrorCount() == 2);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Trailing comments belong to EOF") {
        auto lexer = CreateLexer("#// Test");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 0);

        CheckEOF(lexer.NextToken(), 8, TokenFlags::LeadingSpace);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Whitespace surrounding comments accumulates trivia") {
        const std::string source = "  // Test\r\n\t  #";

        auto lexer = CreateLexer(source);

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#",
            static_cast<std::uint32_t>(source.size() - 1), flags);

        CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(
        LexerFixture, "Documentation line comments follow ordinary termination rules") {
        auto lexer = CreateLexer("/// Documentation\n");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 18, flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Decorative slash sequences are consumed as comments") {
        auto lexer = CreateLexer("////////");

        CheckEOF(lexer.NextToken(), 8, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Repeated EOF preserves trailing comment trivia") {
        auto lexer = CreateLexer("// Test\n");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        const Token first = lexer.NextToken();
        const Token second = lexer.NextToken();

        CheckEOF(first, 8, flags);
        CheckEOF(second, 8, flags);

        CHECK(first == second);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "A standalone slash is not consumed as trivia") {
        auto lexer = CreateLexer("/");

        CheckToken(lexer.NextToken(), TokenKind::Slash, "/", 0);
        CheckEOF(lexer.NextToken(), 1);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Division assignment is not consumed as trivia") {
        auto lexer = CreateLexer("/=");

        CheckToken(lexer.NextToken(), TokenKind::SlashEqual, "/=", 0);
        CheckEOF(lexer.NextToken(), 2);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Large line comments are consumed iteratively") {
        constexpr std::uint32_t length = 100'000;

        const std::string source = "//" + std::string(length, 'a');

        auto lexer = CreateLexer(source);

        CheckEOF(lexer.NextToken(), length + 2, TokenFlags::LeadingSpace);

        CHECK(lexer.GetOffset() == length + 2);
        CHECK_FALSE(diagnostics.HasErrors());
    }
}

} // namespace Moshiro

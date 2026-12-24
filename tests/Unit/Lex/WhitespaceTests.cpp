#include <Moshiro/Basic/UTF8.hpp>

#include "LexerFixture.hpp"

#include <doctest/doctest.h>
#include <string>


namespace Moshiro {

TEST_SUITE("Lex.Whitespace") {
    TEST_CASE_FIXTURE(LexerFixture, "A space is consumed as horizontal whitespace") {
        auto lexer = CreateLexer(" ");

        CheckEOF(lexer.NextToken(), 1, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "A horizontal tab is consumed as whitespace") {
        auto lexer = CreateLexer("\t");

        CheckEOF(lexer.NextToken(), 1, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Consecutive horizontal whitespace is consumed") {
        auto lexer = CreateLexer("  \t \t  ");

        CheckEOF(lexer.NextToken(), 7, TokenFlags::LeadingSpace);

        CHECK(lexer.GetOffset() == 7);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "LF produces a leading newline") {
        auto lexer = CreateLexer("\n");

        CheckEOF(lexer.NextToken(), 1, TokenFlags::LeadingNewline);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "CRLF produces a leading newline") {
        auto lexer = CreateLexer("\r\n");

        CheckEOF(lexer.NextToken(), 2, TokenFlags::LeadingNewline);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Consecutive line endings are consumed") {
        auto lexer = CreateLexer("\n\n\n");

        CheckEOF(lexer.NextToken(), 3, TokenFlags::LeadingNewline);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Mixed line endings preserve byte offsets") {
        auto lexer = CreateLexer("\r\n\n\r\n");

        CheckEOF(lexer.NextToken(), 5, TokenFlags::LeadingNewline);

        CHECK(lexer.GetOffset() == 5);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Horizontal whitespace and line endings combine flags") {
        auto lexer = CreateLexer(" \t\r\n  ");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 6, flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Leading whitespace is excluded from token ranges") {
        auto lexer = CreateLexer("    #");

        const Token token = lexer.NextToken();

        CheckToken(token, TokenKind::Invalid, "#", 4, TokenFlags::LeadingSpace);

        CHECK(token.GetLength() == 1);
        CHECK(lexer.GetOffset() == 5);

        CheckEOF(lexer.NextToken(), 5);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Leading LF is excluded from token ranges") {
        auto lexer = CreateLexer("\n#");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 1, TokenFlags::LeadingNewline);

        CheckEOF(lexer.NextToken(), 2);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Leading CRLF is excluded from token ranges") {
        auto lexer = CreateLexer("\r\n#");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 2, TokenFlags::LeadingNewline);

        CheckEOF(lexer.NextToken(), 3);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Indented tokens retain both trivia flags") {
        auto lexer = CreateLexer("\n    #");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 5, flags);

        CheckEOF(lexer.NextToken(), 6);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Trivia flags reset between tokens") {
        auto lexer = CreateLexer(" #\n##");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 1, TokenFlags::LeadingSpace);

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 3, TokenFlags::LeadingNewline);

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 4);

        CheckEOF(lexer.NextToken(), 5);

        CHECK(diagnostics.GetErrorCount() == 3);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Whitespace between tokens belongs to the following token") {
        auto lexer = CreateLexer("#   #");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 0);

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 4, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 5);

        CHECK(diagnostics.GetErrorCount() == 2);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Trailing horizontal whitespace belongs to EOF") {
        auto lexer = CreateLexer("#  ");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 0);

        CheckEOF(lexer.NextToken(), 3, TokenFlags::LeadingSpace);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Trailing line endings belong to EOF") {
        auto lexer = CreateLexer("#\r\n");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 0);

        CheckEOF(lexer.NextToken(), 3, TokenFlags::LeadingNewline);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Repeated EOF preserves trailing trivia") {
        auto lexer = CreateLexer("# \r\n\t");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 0);

        const Token first = lexer.NextToken();

        CheckEOF(first, 5, flags);

        for (int i = 0; i < 10; ++i) {
            CAPTURE(i);

            const Token eof = lexer.NextToken();

            CHECK(eof == first);
            CHECK(lexer.GetOffset() == 5);
        }

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Whitespace-only EOF remains stable") {
        auto lexer = CreateLexer(" \n\t");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        const Token first = lexer.NextToken();
        const Token second = lexer.NextToken();

        CheckEOF(first, 3, flags);
        CheckEOF(second, 3, flags);

        CHECK(first == second);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Initial BOM does not contribute trivia flags") {
        auto lexer = CreateLexer(std::string{UTF8::BOM} + "  \n");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 6, flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Vertical tabs are rejected") {
        auto lexer = CreateLexer("\v");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "\v", 0);

        CheckEOF(lexer.NextToken(), 1);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Form feeds are rejected") {
        auto lexer = CreateLexer("\f");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "\f", 0);

        CheckEOF(lexer.NextToken(), 1);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Non-breaking spaces are rejected") {
        const std::string source = "\xC2\xA0";

        auto lexer = CreateLexer(source);

        CheckToken(lexer.NextToken(), TokenKind::Invalid, source, 0);

        CheckEOF(lexer.NextToken(), 2);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Large whitespace sequences are consumed iteratively") {
        constexpr std::uint32_t length = 100'000;

        auto lexer = CreateLexer(std::string(length, ' '));

        CheckEOF(lexer.NextToken(), length, TokenFlags::LeadingSpace);

        CHECK(lexer.GetOffset() == length);
        CHECK_FALSE(diagnostics.HasErrors());
    }
}

} // namespace Moshiro

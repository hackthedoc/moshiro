#include <Moshiro/Diagnostics/DiagnosticID.hpp>

#include "LexerFixture.hpp"

#include <cstdint>
#include <doctest/doctest.h>
#include <string>


namespace Moshiro {

TEST_SUITE("Lex.BlockComment") {
    TEST_CASE_FIXTURE(LexerFixture, "Empty block comments are consumed") {
        auto lexer = CreateLexer("/**/");

        CheckEOF(lexer.NextToken(), 4, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Ordinary block comments are consumed") {
        auto lexer = CreateLexer("/* Hello */");

        CheckEOF(lexer.NextToken(), 11, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Consecutive block comments are consumed") {
        auto lexer = CreateLexer("/**//**//**/");

        CheckEOF(lexer.NextToken(), 12, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comments support consecutive asterisks") {
        const std::string source = "/************/";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comments support nested comments") {
        const std::string source = "/* outer /* inner */ outer */";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Empty nested block comments are consumed") {
        auto lexer = CreateLexer("/*/**/*/");

        CheckEOF(lexer.NextToken(), 8, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Multiple nesting levels are supported") {
        const std::string source = "/* A /* B /* C */ B */ A */";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Sibling nested comments are supported") {
        const std::string source = "/* A /* B */ /* C */ D */";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line comment delimiters have no special meaning") {
        const std::string source = "/* // comment */";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Quotation marks have no special meaning") {
        const std::string source = R"(/* "unterminated string */)";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comments support Unicode contents") {
        const std::string source = "/* \xF0\x9F\x8D\x84 */";

        auto lexer = CreateLexer(source);

        CheckEOF(lexer.NextToken(), 10, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comments preserve LF") {
        auto lexer = CreateLexer("/*\n*/");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 5, flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comments preserve CRLF") {
        auto lexer = CreateLexer("/*\r\n*/");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 6, flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Nested comments preserve internal line endings") {
        const std::string source = "/* outer /*\ninner */ outer */";

        auto lexer = CreateLexer(source);

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()), flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comments separate adjacent tokens") {
        auto lexer = CreateLexer("#/**/#");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 0);

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 5, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 6);

        CHECK(diagnostics.GetErrorCount() == 2);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Multiline block comments separate adjacent tokens") {
        auto lexer = CreateLexer("#/*\n*/#");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 0);
        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 6, flags);

        CheckEOF(lexer.NextToken(), 7);

        CHECK(diagnostics.GetErrorCount() == 2);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comments stop at their matching delimiter") {
        auto lexer = CreateLexer("/* A /* B */ C */#");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 17, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 18);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block and line comments accumulate trivia") {
        const std::string source = "/* A */ // B\n/* C */";

        auto lexer = CreateLexer(source);

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()), flags);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Documentation block comments use ordinary nesting rules") {
        const std::string source = "/** Documentation /* nested */ */";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unterminated block comments produce diagnostics") {
        const std::string source = "/* unfinished";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::UnterminatedBlockComment);
        CHECK(errors[0].GetLocation().GetOffset() == 0);

        const auto& primary = errors[0].GetPrimaryLabel();

        REQUIRE(primary.has_value());

        CHECK(primary->range.GetBegin().GetOffset() == 0);
        CHECK(primary->range.GetLength() == 2);
    }

    TEST_CASE_FIXTURE(LexerFixture, "An opening delimiter alone is unterminated") {
        auto lexer = CreateLexer("/*");

        CheckEOF(lexer.NextToken(), 2, TokenFlags::LeadingSpace);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::UnterminatedBlockComment);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Overlapping delimiters cannot close a block comment") {
        auto lexer = CreateLexer("/*/");

        CheckEOF(lexer.NextToken(), 3, TokenFlags::LeadingSpace);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::UnterminatedBlockComment);
    }

    TEST_CASE_FIXTURE(LexerFixture, "A trailing asterisk does not close a block comment") {
        auto lexer = CreateLexer("/**");

        CheckEOF(lexer.NextToken(), 3, TokenFlags::LeadingSpace);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::UnterminatedBlockComment);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unterminated comments preserve their opening offset") {
        auto lexer = CreateLexer("   /* unfinished");

        const Token eof = lexer.NextToken();

        CHECK(eof.IsEOF());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::UnterminatedBlockComment);
        CHECK(errors[0].GetLocation().GetOffset() == 3);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unterminated outer comments retain their opening location") {
        const std::string source = "/* outer /* inner */";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::UnterminatedBlockComment);
        CHECK(errors[0].GetLocation().GetOffset() == 0);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Multiple unmatched delimiters produce one diagnostic") {
        const std::string source = "/* outer /* inner";

        auto lexer = CreateLexer(source);

        CheckEOF(
            lexer.NextToken(), static_cast<std::uint32_t>(source.size()), TokenFlags::LeadingSpace);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::UnterminatedBlockComment);
        CHECK(errors[0].GetLocation().GetOffset() == 0);

        const auto remarks = errors[0].GetRemarks();

        REQUIRE(remarks.size() == 2);

        CHECK(remarks[0].kind == DiagnosticRemarkKind::Note);
        CHECK(remarks[0].message == "2 block comment delimiters remain unmatched");

        CHECK(remarks[1].kind == DiagnosticRemarkKind::Help);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unterminated comments preserve newline information") {
        auto lexer = CreateLexer("/*\n");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 3, flags);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(
        LexerFixture, "Repeated EOF does not repeat unterminated comment diagnostics") {
        auto lexer = CreateLexer("/*");

        const Token first = lexer.NextToken();
        const Token second = lexer.NextToken();

        CheckEOF(first, 2, TokenFlags::LeadingSpace);
        CheckEOF(second, 2, TokenFlags::LeadingSpace);

        CHECK(first == second);
        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Deeply nested block comments are consumed iteratively") {
        constexpr std::uint32_t depth = 100'000;

        std::string source;
        source.reserve(depth * 4);

        for (std::uint32_t i = 0; i < depth; ++i) {
            source += "/*";
        }

        for (std::uint32_t i = 0; i < depth; ++i) {
            source += "*/";
        }

        auto lexer = CreateLexer(std::move(source));

        CheckEOF(lexer.NextToken(), depth * 4, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }
}

} // namespace Moshiro

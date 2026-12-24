#include <Moshiro/Diagnostics/DiagnosticID.hpp>

#include "LexerFixture.hpp"

#include <cstdint>
#include <doctest/doctest.h>
#include <string>


namespace Moshiro {

TEST_SUITE("Lex.QuotedIdentifier") {
    TEST_CASE_FIXTURE(LexerFixture, "Quoted identifiers are recognized") {
        auto lexer = CreateLexer(R"(@"hello")");

        CheckToken(lexer.NextToken(), TokenKind::QuotedIdentifier, R"(@"hello")", 0);

        CheckEOF(lexer.NextToken(), 8);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Quoted keywords remain identifiers") {
        auto lexer = CreateLexer(R"(@"return")");

        const Token token = lexer.NextToken();

        CheckToken(token, TokenKind::QuotedIdentifier, R"(@"return")", 0);

        CHECK(IsIdentifier(token.GetKind()));
        CHECK_FALSE(IsKeyword(token.GetKind()));

        CheckEOF(lexer.NextToken(), 9);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Quoted identifiers support spaces") {
        const std::string source = R"(@"player health")";

        auto lexer = CreateLexer(source);

        CheckToken(lexer.NextToken(), TokenKind::QuotedIdentifier, source, 0);

        CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Quoted identifiers support Unicode") {
        const std::string source = "@\"\xF0\x9F\x8D\x84\"";

        auto lexer = CreateLexer(source);

        CheckToken(lexer.NextToken(), TokenKind::QuotedIdentifier, source, 0);

        CheckEOF(lexer.NextToken(), 7);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Escaped quotation marks are accepted") {
        const std::string source = R"(@"say \"Hello\"")";

        auto lexer = CreateLexer(source);

        CheckToken(lexer.NextToken(), TokenKind::QuotedIdentifier, source, 0);

        CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Escaped backslashes are accepted") {
        const std::string source = R"(@"path\\name")";

        auto lexer = CreateLexer(source);

        CheckToken(lexer.NextToken(), TokenKind::QuotedIdentifier, source, 0);

        CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Empty quoted identifiers are rejected") {
        auto lexer = CreateLexer(R"(@"")");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, R"(@"")", 0);

        CheckEOF(lexer.NextToken(), 3);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::EmptyQuotedIdentifier);
        CHECK(errors[0].GetLocation().GetOffset() == 0);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Quoted discard identifiers are rejected") {
        auto lexer = CreateLexer(R"(@"_")");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, R"(@"_")", 0);

        CheckEOF(lexer.NextToken(), 4);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::QuotedDiscardIdentifier);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unsupported escapes produce an invalid token") {
        const std::string source = R"(@"bad\qname")";

        auto lexer = CreateLexer(source);

        CheckToken(lexer.NextToken(), TokenKind::Invalid, source, 0);

        CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::InvalidEscapeSequence);
        CHECK(errors[0].GetLocation().GetOffset() == 5);

        const auto& primary = errors[0].GetPrimaryLabel();

        REQUIRE(primary.has_value());

        CHECK(primary->range.GetLength() == 2);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Invalid escapes preserve subsequent tokens") {
        auto lexer = CreateLexer(R"(@"bad\q" next)");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, R"(@"bad\q")", 0);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "next", 9, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 13);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unterminated quoted identifiers are rejected") {
        const std::string source = "@\"unfinished";

        auto lexer = CreateLexer(source);

        CheckToken(lexer.NextToken(), TokenKind::Invalid, source, 0);

        CheckEOF(lexer.NextToken(), 12);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::UnterminatedQuotedIdentifier);
        CHECK(errors[0].GetLocation().GetOffset() == 0);

        const auto& primary = errors[0].GetPrimaryLabel();

        REQUIRE(primary.has_value());

        CHECK(primary->range.GetLength() == 2);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unterminated quoted identifiers preserve the next line") {
        auto lexer = CreateLexer("@\"unfinished\nreturn");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "@\"unfinished", 0);

        CheckToken(
            lexer.NextToken(), TokenKind::KwReturn, "return", 13, TokenFlags::LeadingNewline);

        CheckEOF(lexer.NextToken(), 19);

        CHECK(diagnostics.GetErrorCount() == 1);
    }
}

} // namespace Moshiro

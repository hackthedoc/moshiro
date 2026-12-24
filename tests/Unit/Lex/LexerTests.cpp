#include <Moshiro/Basic/UTF8.hpp>
#include <Moshiro/Diagnostics/DiagnosticID.hpp>

#include "LexerFixture.hpp"

#include <doctest/doctest.h>
#include <string>
#include <type_traits>

namespace Moshiro {

TEST_SUITE("Lex.Lexer") {
    TEST_CASE("Lexer ownership semantics are preserved") {
        static_assert(!std::is_copy_constructible_v<Lexer>);
        static_assert(!std::is_copy_assignable_v<Lexer>);
        static_assert(!std::is_move_constructible_v<Lexer>);
        static_assert(!std::is_move_assignable_v<Lexer>);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Lexer retains its source identity") {
        const auto file = loader.LoadMemory("main.mosh", "");

        REQUIRE(file.has_value());

        Lexer lexer{sources, *file, diagnostics};

        CHECK(lexer.GetFileID() == *file);
        CHECK(lexer.GetOffset() == 0);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Lexer begins at the first source byte") {
        auto lexer = CreateLexer("#");

        CHECK(lexer.GetOffset() == 0);
        CHECK(lexer.GetFileID().IsValid());
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Empty source produces EOF") {
        auto lexer = CreateLexer("");

        const Token eof = lexer.NextToken();

        CheckEOF(eof, 0);

        CHECK(lexer.GetOffset() == 0);
        CHECK(eof.GetLocation().GetFileID() == lexer.GetFileID());
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Repeated EOF requests are stable") {
        auto lexer = CreateLexer("");

        const Token first = lexer.NextToken();
        const Token second = lexer.NextToken();
        const Token third = lexer.NextToken();

        CheckEOF(first, 0);
        CheckEOF(second, 0);
        CheckEOF(third, 0);

        CHECK(first == second);
        CHECK(second == third);

        CHECK(lexer.GetOffset() == 0);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Initial BOM is skipped") {
        auto lexer = CreateLexer(std::string{UTF8::BOM} + "#");

        CHECK(lexer.GetOffset() == 3);
        CHECK_FALSE(diagnostics.HasErrors());

        const Token token = lexer.NextToken();

        CheckToken(token, TokenKind::Invalid, "#", 3);

        CHECK(lexer.GetOffset() == 4);
    }

    TEST_CASE_FIXTURE(LexerFixture, "BOM-only source produces EOF") {
        auto lexer = CreateLexer(std::string{UTF8::BOM});

        CHECK(lexer.GetOffset() == 3);

        const Token eof = lexer.NextToken();

        CheckEOF(eof, 3);

        CHECK(lexer.GetOffset() == 3);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "BOM-only EOF remains stable") {
        auto lexer = CreateLexer(std::string{UTF8::BOM});

        const Token first = lexer.NextToken();
        const Token second = lexer.NextToken();

        CheckEOF(first, 3);
        CheckEOF(second, 3);

        CHECK(first == second);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "BOM handling preserves original source contents") {
        const std::string source = std::string{UTF8::BOM} + "#";

        auto lexer = CreateLexer(source);

        const auto text = sources.GetText(lexer.GetFileID());

        REQUIRE(text.has_value());

        CHECK(*text == source);
        CHECK(text->size() == 4);
        CHECK(lexer.GetOffset() == 3);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unexpected ASCII characters produce invalid tokens") {
        auto lexer = CreateLexer("#");

        const Token token = lexer.NextToken();

        CheckToken(token, TokenKind::Invalid, "#", 0);

        CHECK_FALSE(token.IsValid());
        CHECK_FALSE(token.IsEOF());

        CHECK(lexer.GetOffset() == 1);
        CHECK(diagnostics.HasErrors());
        CHECK_FALSE(diagnostics.HasFatalError());

        CheckEOF(lexer.NextToken(), 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unexpected characters produce precise diagnostics") {
        auto lexer = CreateLexer("#");

        const Token token = lexer.NextToken();

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        const auto& error = errors.front();

        CHECK(error.GetID() == DiagnosticID::UnexpectedCharacter);
        CHECK(error.GetLocation() == token.GetLocation());
        CHECK(error.GetLocation().GetFileID() == lexer.GetFileID());
        CHECK(error.GetLocation().GetOffset() == 0);

        const auto& primary = error.GetPrimaryLabel();

        REQUIRE(primary.has_value());

        CHECK(primary->range == token.GetRange());
        CHECK(primary->message == "unexpected character U+0023");
    }

    TEST_CASE_FIXTURE(LexerFixture, "Consecutive unexpected characters preserve forward progress") {
        auto lexer = CreateLexer("###");

        for (std::uint32_t i = 0; i < 3; ++i) {
            CAPTURE(i);

            const auto previousOffset = lexer.GetOffset();
            const Token token = lexer.NextToken();

            CheckToken(token, TokenKind::Invalid, "#", i);

            CHECK(lexer.GetOffset() > previousOffset);
            CHECK(lexer.GetOffset() == i + 1);
        }

        CheckEOF(lexer.NextToken(), 3);

        CHECK(diagnostics.GetErrorCount() == 3);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Two-byte Unicode characters produce one invalid token") {
        const std::string source = "\xC3\xA9";

        auto lexer = CreateLexer(source);

        const Token token = lexer.NextToken();

        CheckToken(token, TokenKind::Invalid, source, 0);

        CHECK(token.GetLength() == 2);
        CHECK(lexer.GetOffset() == 2);
        CHECK(diagnostics.GetErrorCount() == 1);

        CheckEOF(lexer.NextToken(), 2);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Three-byte Unicode characters produce one invalid token") {
        const std::string source = "\xE2\x82\xAC";

        auto lexer = CreateLexer(source);

        const Token token = lexer.NextToken();

        CheckToken(token, TokenKind::Invalid, source, 0);

        CHECK(token.GetLength() == 3);
        CHECK(lexer.GetOffset() == 3);
        CHECK(diagnostics.GetErrorCount() == 1);

        CheckEOF(lexer.NextToken(), 3);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Four-byte Unicode characters produce one invalid token") {
        const std::string source = "\xF0\x9F\x8D\x84";

        auto lexer = CreateLexer(source);

        const Token token = lexer.NextToken();

        CheckToken(token, TokenKind::Invalid, source, 0);

        CHECK(token.GetLength() == 4);
        CHECK(lexer.GetOffset() == 4);
        CHECK(diagnostics.GetErrorCount() == 1);

        CheckEOF(lexer.NextToken(), 4);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unicode diagnostics cover the complete scalar value") {
        const std::string source = "\xF0\x9F\x8D\x84";

        auto lexer = CreateLexer(source);

        const Token token = lexer.NextToken();

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        const auto& error = errors.front();

        CHECK(error.GetID() == DiagnosticID::UnexpectedCharacter);
        CHECK(error.GetLocation() == token.GetLocation());

        const auto& primary = error.GetPrimaryLabel();

        REQUIRE(primary.has_value());

        CHECK(primary->range == token.GetRange());
        CHECK(primary->range.GetLength() == 4);
        CHECK(primary->message == "unexpected character U+1F344");
    }

    TEST_CASE_FIXTURE(LexerFixture, "Mixed character widths preserve byte offsets") {
        const std::string mushroom = "\xF0\x9F\x8D\x84";
        const std::string source = "#" + mushroom + "#";

        auto lexer = CreateLexer(source);

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 0);
        CheckToken(lexer.NextToken(), TokenKind::Invalid, mushroom, 1);
        CheckToken(lexer.NextToken(), TokenKind::Invalid, "#", 5);

        CheckEOF(lexer.NextToken(), 6);

        CHECK(diagnostics.GetErrorCount() == 3);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 3);

        CHECK(errors[0].GetLocation().GetOffset() == 0);
        CHECK(errors[1].GetLocation().GetOffset() == 1);
        CHECK(errors[2].GetLocation().GetOffset() == 5);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unexpected Unicode whitespace is diagnosed") {
        const std::string source = "\xC2\xA0";

        auto lexer = CreateLexer(source);

        const Token token = lexer.NextToken();

        CheckToken(token, TokenKind::Invalid, source, 0);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        const auto& primary = errors.front().GetPrimaryLabel();

        REQUIRE(primary.has_value());

        CHECK(primary->message == "unexpected character U+00A0");

        CheckEOF(lexer.NextToken(), 2);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unexpected characters after a BOM retain original offsets") {
        const std::string source = std::string{UTF8::BOM} + "#";

        auto lexer = CreateLexer(source);

        const Token token = lexer.NextToken();

        CheckToken(token, TokenKind::Invalid, "#", 3);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors.front().GetLocation().GetOffset() == 3);

        CheckEOF(lexer.NextToken(), 4);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Repeated EOF does not emit additional diagnostics") {
        auto lexer = CreateLexer("#");

        const Token invalid = lexer.NextToken();

        REQUIRE(invalid.Is(TokenKind::Invalid));
        REQUIRE(diagnostics.GetErrorCount() == 1);

        const Token first = lexer.NextToken();

        for (int i = 0; i < 10; ++i) {
            CAPTURE(i);

            const Token eof = lexer.NextToken();

            CHECK(eof == first);
            CHECK(eof.IsEOF());
            CHECK(lexer.GetOffset() == 1);
        }

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Tokens remain usable after the lexer advances") {
        auto lexer = CreateLexer("##");

        const Token first = lexer.NextToken();
        const Token second = lexer.NextToken();
        const Token eof = lexer.NextToken();

        CheckToken(first, TokenKind::Invalid, "#", 0);
        CheckToken(second, TokenKind::Invalid, "#", 1);

        CheckEOF(eof, 2);

        CHECK(first != second);
    }

    TEST_CASE("Fatal diagnostics do not force premature EOF") {
        LexerFixture fixture{DiagnosticOptions{.errorLimit = 1}};

        auto lexer = fixture.CreateLexer("###");

        const Token first = lexer.NextToken();

        fixture.CheckToken(first, TokenKind::Invalid, "#", 0);

        REQUIRE(fixture.diagnostics.HasFatalError());

        CHECK(lexer.GetOffset() == 1);

        const Token second = lexer.NextToken();

        fixture.CheckToken(second, TokenKind::Invalid, "#", 1);

        CHECK_FALSE(second.IsEOF());
        CHECK(lexer.GetOffset() == 2);

        const Token third = lexer.NextToken();

        fixture.CheckToken(third, TokenKind::Invalid, "#", 2);

        CHECK_FALSE(third.IsEOF());
        CHECK(lexer.GetOffset() == 3);

        fixture.CheckEOF(lexer.NextToken(), 3);
    }

    TEST_CASE("Fatal diagnostics suppress additional lexical diagnostics") {
        LexerFixture fixture{DiagnosticOptions{.errorLimit = 1}};

        auto lexer = fixture.CreateLexer("###");

        const Token first = lexer.NextToken();

        REQUIRE(first.Is(TokenKind::Invalid));
        REQUIRE(fixture.diagnostics.HasFatalError());

        const auto initialCount = fixture.diagnostics.GetDiagnostics().size();

        REQUIRE(initialCount == 2);

        const Token second = lexer.NextToken();
        const Token third = lexer.NextToken();

        CHECK(second.Is(TokenKind::Invalid));
        CHECK(third.Is(TokenKind::Invalid));

        const auto errors = fixture.diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == initialCount);

        CHECK(errors[0].GetID() == DiagnosticID::UnexpectedCharacter);
        CHECK(errors[1].GetID() == DiagnosticID::TooManyErrors);

        fixture.CheckEOF(lexer.NextToken(), 3);
    }

    TEST_CASE("Consumers can stop lexical analysis after a fatal diagnostic") {
        LexerFixture fixture{DiagnosticOptions{.errorLimit = 1}};

        auto lexer = fixture.CreateLexer("###");

        std::size_t consumed = 0;

        while (!fixture.diagnostics.HasFatalError()) {
            const Token token = lexer.NextToken();

            if (token.IsEOF()) {
                break;
            }

            ++consumed;

            REQUIRE(consumed <= 3);
        }

        CHECK(consumed == 1);
        CHECK(lexer.GetOffset() == 1);
        CHECK(fixture.diagnostics.HasFatalError());
    }

    TEST_CASE("Unlimited diagnostics permit complete lexical recovery") {
        LexerFixture fixture{DiagnosticOptions{.errorLimit = 0}};

        constexpr std::size_t count = 100;

        auto lexer = fixture.CreateLexer(std::string(count, '#'));

        for (std::size_t i = 0; i < count; ++i) {
            CAPTURE(i);

            const Token token = lexer.NextToken();

            CHECK(token.Is(TokenKind::Invalid));
            CHECK(token.GetLocation().GetOffset() == i);
            CHECK(token.GetLength() == 1);
        }

        fixture.CheckEOF(lexer.NextToken(), 100);

        CHECK(fixture.diagnostics.GetErrorCount() == count);
        CHECK_FALSE(fixture.diagnostics.HasFatalError());
    }
}

} // namespace Moshiro

#include <Moshiro/Basic/UTF8.hpp>

#include "LexerFixture.hpp"

#include <array>
#include <cstdint>
#include <doctest/doctest.h>
#include <string>
#include <string_view>


namespace Moshiro {

TEST_SUITE("Lex.Identifier") {
    TEST_CASE_FIXTURE(LexerFixture, "Single-letter identifiers are recognized") {
        auto lexer = CreateLexer("x");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "x", 0);
        CheckEOF(lexer.NextToken(), 1);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Ordinary identifiers are recognized") {
        auto lexer = CreateLexer("health");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "health", 0);
        CheckEOF(lexer.NextToken(), 6);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Identifiers preserve their original case") {
        auto lexer = CreateLexer("value Value VALUE");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "value", 0);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "Value", 6, TokenFlags::LeadingSpace);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "VALUE", 12, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 17);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Identifiers allow mixed letter cases") {
        auto lexer = CreateLexer("GPUDevice");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "GPUDevice", 0);
        CheckEOF(lexer.NextToken(), 9);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Identifiers allow trailing decimal digits") {
        auto lexer = CreateLexer("entity42");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "entity42", 0);
        CheckEOF(lexer.NextToken(), 8);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Identifiers allow intermediate digits") {
        auto lexer = CreateLexer("Vec3Position");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "Vec3Position", 0);

        CheckEOF(lexer.NextToken(), 12);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Identifiers allow leading underscores") {
        auto lexer = CreateLexer("_internal");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "_internal", 0);
        CheckEOF(lexer.NextToken(), 9);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Identifiers allow trailing underscores") {
        auto lexer = CreateLexer("temporary_");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "temporary_", 0);
        CheckEOF(lexer.NextToken(), 10);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Identifiers allow consecutive underscores") {
        auto lexer = CreateLexer("player__health");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "player__health", 0);

        CheckEOF(lexer.NextToken(), 14);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "A standalone underscore is a discard") {
        auto lexer = CreateLexer("_");

        const Token token = lexer.NextToken();

        CheckToken(token, TokenKind::Discard, "_", 0);

        CHECK(token.IsValid());
        CHECK(IsIdentifier(token.GetKind()));
        CHECK_FALSE(IsKeyword(token.GetKind()));

        CheckEOF(lexer.NextToken(), 1);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Multiple underscores form an ordinary identifier") {
        auto lexer = CreateLexer("__");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "__", 0);
        CheckEOF(lexer.NextToken(), 2);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "An underscore followed by digits forms an identifier") {
        auto lexer = CreateLexer("_42");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "_42", 0);
        CheckEOF(lexer.NextToken(), 3);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Discard identifiers remain separate across whitespace") {
        auto lexer = CreateLexer("_ _");

        CheckToken(lexer.NextToken(), TokenKind::Discard, "_", 0);

        CheckToken(lexer.NextToken(), TokenKind::Discard, "_", 2, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 3);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Reserved keywords are recognized after complete scanning") {
        auto lexer = CreateLexer("return");

        CheckToken(lexer.NextToken(), TokenKind::KwReturn, "return", 0);
        CheckEOF(lexer.NextToken(), 6);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Keyword prefixes remain part of identifiers") {
        auto lexer = CreateLexer("returnValue");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "returnValue", 0);

        CheckEOF(lexer.NextToken(), 11);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Keyword suffixes remain part of identifiers") {
        auto lexer = CreateLexer("myreturn");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "myreturn", 0);
        CheckEOF(lexer.NextToken(), 8);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Keyword recognition is case-sensitive") {
        auto lexer = CreateLexer("return Return RETURN");

        CheckToken(lexer.NextToken(), TokenKind::KwReturn, "return", 0);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "Return", 7, TokenFlags::LeadingSpace);

        CheckToken(
            lexer.NextToken(), TokenKind::Identifier, "RETURN", 14, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 20);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Keywords followed by digits remain identifiers") {
        auto lexer = CreateLexer("return42");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "return42", 0);
        CheckEOF(lexer.NextToken(), 8);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Keywords followed by underscores remain identifiers") {
        auto lexer = CreateLexer("struct_");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "struct_", 0);
        CheckEOF(lexer.NextToken(), 7);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Built-in types remain ordinary identifiers") {
        auto lexer = CreateLexer("int float bool string");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "int", 0);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "float", 4, TokenFlags::LeadingSpace);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "bool", 10, TokenFlags::LeadingSpace);

        CheckToken(
            lexer.NextToken(), TokenKind::Identifier, "string", 15, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 21);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Contextual method names remain identifiers") {
        auto lexer = CreateLexer("Init Drop");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "Init", 0);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "Drop", 5, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 9);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Boolean and null literals produce keyword tokens") {
        auto lexer = CreateLexer("true false null");

        CheckToken(lexer.NextToken(), TokenKind::KwTrue, "true", 0);

        CheckToken(lexer.NextToken(), TokenKind::KwFalse, "false", 5, TokenFlags::LeadingSpace);

        CheckToken(lexer.NextToken(), TokenKind::KwNull, "null", 11, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 15);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "All reserved keywords produce their expected tokens") {
        constexpr auto keywords = std::array{
#define MOSHIRO_KEYWORD(Name, Spelling) TokenKind::Kw##Name,
#include <Moshiro/Lex/TokenKinds.def>
        };

        std::string source;

        for (const auto kind : keywords) {
            source += GetTokenSpelling(kind);
            source += ' ';
        }

        auto lexer = CreateLexer(source);

        std::uint32_t offset = 0;

        for (const auto kind : keywords) {
            const auto spelling = GetTokenSpelling(kind);

            CAPTURE(spelling);

            const auto flags = offset == 0 ? TokenFlags::None : TokenFlags::LeadingSpace;

            CheckToken(lexer.NextToken(), kind, spelling, offset, flags);

            offset += static_cast<std::uint32_t>(spelling.size()) + 1;
        }

        CheckEOF(lexer.NextToken(), offset, TokenFlags::LeadingSpace);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Xor is an ordinary identifier") {
        auto lexer = CreateLexer("xor");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "xor", 0);
        CheckEOF(lexer.NextToken(), 3);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Assignment after xor starts a separate token") {
        auto lexer = CreateLexer("xor=mask");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "xor", 0);
        CheckToken(lexer.NextToken(), TokenKind::Equal, "=", 3);
        CheckToken(lexer.NextToken(), TokenKind::Identifier, "mask", 4);
        CheckEOF(lexer.NextToken(), 8);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Xor can name a declaration") {
        auto lexer = CreateLexer("xor := mask");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::ColonEqual,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Equality following xor uses longest match") {
        auto lexer = CreateLexer("xor==mask");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::EqualEqual,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Trivia separates xor and assignment") {
        auto lexer = CreateLexer("xor = xor/**/=");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::Equal,
                                      TokenKind::Identifier,
                                      TokenKind::Equal,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "An identifier ending in xor remains an identifier") {
        auto lexer = CreateLexer("axor=");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "axor", 0);

        CHECK(lexer.GetOffset() == 4);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Identifiers containing xor remain identifiers") {
        auto lexer = CreateLexer("xorMask");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "xorMask", 0);
        CheckEOF(lexer.NextToken(), 7);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Comments separate adjacent identifiers") {
        auto lexer = CreateLexer("first/**/second");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "first", 0);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "second", 9, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 15);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Multiline comments preserve identifier separation") {
        auto lexer = CreateLexer("first/*\n*/second");

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "first", 0);
        CheckToken(lexer.NextToken(), TokenKind::Identifier, "second", 10, flags);

        CheckEOF(lexer.NextToken(), 16);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Newlines preserve keyword boundaries") {
        auto lexer = CreateLexer("return\nvalue");

        CheckToken(lexer.NextToken(), TokenKind::KwReturn, "return", 0);

        CheckToken(
            lexer.NextToken(), TokenKind::Identifier, "value", 7, TokenFlags::LeadingNewline);

        CheckEOF(lexer.NextToken(), 12);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Initial BOM preserves identifier offsets") {
        auto lexer = CreateLexer(std::string{UTF8::BOM} + "health");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "health", 3);
        CheckEOF(lexer.NextToken(), 9);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Invalid Unicode separates ordinary identifiers") {
        const std::string unicode = "\xC3\xA9";

        auto lexer = CreateLexer("first" + unicode + "second");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "first", 0);
        CheckToken(lexer.NextToken(), TokenKind::Invalid, unicode, 5);
        CheckToken(lexer.NextToken(), TokenKind::Identifier, "second", 7);

        CheckEOF(lexer.NextToken(), 13);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Large identifiers preserve their complete source range") {
        constexpr std::uint32_t length = 100'000;

        const std::string identifier(length, 'a');

        auto lexer = CreateLexer(identifier);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, identifier, 0);

        CheckEOF(lexer.NextToken(), length);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Declaration words preserve lexical structure") {
    const std::string source =
        "/// Represents a player.\n"
        "public struct Player\n"
        "    Health\n"
        "    _internal\n"
        "    return";

    auto lexer = CreateLexer(source);

    constexpr auto indented =
        TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

    CheckToken(
        lexer.NextToken(),
        TokenKind::KwPublic,
        "public",
        25,
        indented
    );

    CheckToken(
        lexer.NextToken(),
        TokenKind::KwStruct,
        "struct",
        32,
        TokenFlags::LeadingSpace
    );

    CheckToken(
        lexer.NextToken(),
        TokenKind::Identifier,
        "Player",
        39,
        TokenFlags::LeadingSpace
    );

    CheckToken(
        lexer.NextToken(),
        TokenKind::Identifier,
        "Health",
        50,
        indented
    );

    CheckToken(
        lexer.NextToken(),
        TokenKind::Identifier,
        "_internal",
        61,
        indented
    );

    CheckToken(
        lexer.NextToken(),
        TokenKind::KwReturn,
        "return",
        75,
        indented
    );

    CheckEOF(lexer.NextToken(), 81);

    CHECK_FALSE(diagnostics.HasErrors());
}
}

} // namespace Moshiro

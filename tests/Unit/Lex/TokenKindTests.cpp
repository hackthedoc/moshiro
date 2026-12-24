#include "Moshiro/Lex/TokenKind.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <doctest/doctest.h>
#include <string_view>
#include <type_traits>

namespace Moshiro {
namespace {

constexpr auto AllTokenKinds = std::array{
#define MOSHIRO_TOKEN(Name) TokenKind::Name,
#include "Moshiro/Lex/TokenKinds.def"
};

constexpr auto KeywordKinds = std::array{
#define MOSHIRO_KEYWORD(Name, Spelling) TokenKind::Kw##Name,
#include "Moshiro/Lex/TokenKinds.def"
};

constexpr auto OperatorKinds = std::array{
#define MOSHIRO_OPERATOR(Name, Spelling) TokenKind::Name,
#include "Moshiro/Lex/TokenKinds.def"
};

constexpr auto PunctuationKinds = std::array{
#define MOSHIRO_PUNCTUATION(Name, Spelling) TokenKind::Name,
#include "Moshiro/Lex/TokenKinds.def"
};

constexpr auto IdentifierKinds = std::array{
#define MOSHIRO_IDENTIFIER(Name, Spelling) TokenKind::Name,
#include "Moshiro/Lex/TokenKinds.def"
};

constexpr auto LiteralKinds = std::array{
#define MOSHIRO_LITERAL(Name) TokenKind::Name,
#include "Moshiro/Lex/TokenKinds.def"
};

constexpr auto InterpolationKinds = std::array{
#define MOSHIRO_INTERPOLATION(Name, Spelling) TokenKind::Name,
#include "Moshiro/Lex/TokenKinds.def"
};

} // namespace

TEST_SUITE("Lex.TokenKind") {
    TEST_CASE("Token kinds retain their compact representation") {
        static_assert(sizeof(TokenKind) == 1);

        static_assert(std::is_same_v<std::underlying_type_t<TokenKind>, std::uint8_t>);

        CHECK(static_cast<std::uint8_t>(TokenKind::Invalid) == 0);
        CHECK(TokenKind{} == TokenKind::Invalid);
    }

    TEST_CASE("Token inventory matches the lexical specification") {
        CHECK(AllTokenKinds.size() == 112);
        CHECK(KeywordKinds.size() == 40);
        CHECK(OperatorKinds.size() == 42);
        CHECK(PunctuationKinds.size() == 14);
        CHECK(IdentifierKinds.size() == 3);
        CHECK(LiteralKinds.size() == 5);
        CHECK(InterpolationKinds.size() == 6);

        CHECK(AllTokenKinds.size() == static_cast<std::size_t>(TokenKind::Count));
    }

    TEST_CASE("Token kinds have contiguous values") {
        for (std::size_t i = 0; i < AllTokenKinds.size(); ++i) {
            CAPTURE(i);

            CHECK(static_cast<std::size_t>(AllTokenKinds[i]) == i);
        }
    }

    TEST_CASE("Token validity excludes invalid values and sentinels") {
        CHECK_FALSE(IsValidTokenKind(TokenKind::Invalid));
        CHECK_FALSE(IsValidTokenKind(TokenKind::Count));
        CHECK_FALSE(IsValidTokenKind(static_cast<TokenKind>(255)));

        CHECK(IsValidTokenKind(TokenKind::EndOfFile));

        for (const auto kind : AllTokenKinds) {
            if (kind == TokenKind::Invalid) {
                continue;
            }

            CAPTURE(GetTokenName(kind));

            CHECK(IsValidTokenKind(kind));
        }
    }

    TEST_CASE("Every token kind has a nonempty name") {
        for (const auto kind : AllTokenKinds) {
            CAPTURE(static_cast<unsigned>(kind));

            CHECK_FALSE(GetTokenName(kind).empty());
        }
    }

    TEST_CASE("Token names are unique") {
        for (std::size_t i = 0; i < AllTokenKinds.size(); ++i) {
            for (std::size_t j = i + 1; j < AllTokenKinds.size(); ++j) {
                const auto first = GetTokenName(AllTokenKinds[i]);
                const auto second = GetTokenName(AllTokenKinds[j]);

                CAPTURE(first);
                CAPTURE(second);

                CHECK(first != second);
            }
        }
    }

    TEST_CASE("Token names preserve their enumeration names") {
        CHECK(GetTokenName(TokenKind::Invalid) == "Invalid");
        CHECK(GetTokenName(TokenKind::EndOfFile) == "EndOfFile");
        CHECK(GetTokenName(TokenKind::Identifier) == "Identifier");
        CHECK(GetTokenName(TokenKind::IntegerLiteral) == "IntegerLiteral");
        CHECK(GetTokenName(TokenKind::KwReturn) == "KwReturn");
        CHECK(GetTokenName(TokenKind::Plus) == "Plus");
        CHECK(GetTokenName(TokenKind::LeftBrace) == "LeftBrace");
    }

    TEST_CASE("Source-dependent tokens have no fixed spelling") {
        CHECK(GetTokenSpelling(TokenKind::Invalid).empty());
        CHECK(GetTokenSpelling(TokenKind::EndOfFile).empty());
        CHECK(GetTokenSpelling(TokenKind::Identifier).empty());
        CHECK(GetTokenSpelling(TokenKind::QuotedIdentifier).empty());
        CHECK(GetTokenSpelling(TokenKind::StringText).empty());
        CHECK(GetTokenSpelling(TokenKind::FormatText).empty());

        for (const auto kind : LiteralKinds) {
            CAPTURE(GetTokenName(kind));

            CHECK(GetTokenSpelling(kind).empty());
        }
    }

    TEST_CASE("Identifiers are classified correctly") {
        for (const auto kind : IdentifierKinds) {
            CAPTURE(GetTokenName(kind));

            CHECK(IsIdentifier(kind));
        }

        CHECK(GetTokenSpelling(TokenKind::Discard) == "_");

        CHECK_FALSE(IsIdentifier(TokenKind::KwReturn));
        CHECK_FALSE(IsIdentifier(TokenKind::IntegerLiteral));
    }

    TEST_CASE("Keywords have names and fixed spellings") {
        for (const auto kind : KeywordKinds) {
            const auto name = GetTokenName(kind);
            const auto spelling = GetTokenSpelling(kind);

            CAPTURE(name);
            CAPTURE(spelling);

            CHECK(IsKeyword(kind));
            CHECK(name.starts_with("Kw"));
            CHECK_FALSE(spelling.empty());

            for (const char character : spelling) {
                CHECK(character >= 'a');
                CHECK(character <= 'z');
            }
        }
    }

    TEST_CASE("Reserved keywords preserve their spellings") {
        CHECK(GetTokenSpelling(TokenKind::KwAbstract) == "abstract");
        CHECK(GetTokenSpelling(TokenKind::KwAs) == "as");
        CHECK(GetTokenSpelling(TokenKind::KwBase) == "base");
        CHECK(GetTokenSpelling(TokenKind::KwBreak) == "break");
        CHECK(GetTokenSpelling(TokenKind::KwCatch) == "catch");
        CHECK(GetTokenSpelling(TokenKind::KwConst) == "const");
        CHECK(GetTokenSpelling(TokenKind::KwContinue) == "continue");
        CHECK(GetTokenSpelling(TokenKind::KwElse) == "else");
        CHECK(GetTokenSpelling(TokenKind::KwEnum) == "enum");
        CHECK(GetTokenSpelling(TokenKind::KwExport) == "export");
        CHECK(GetTokenSpelling(TokenKind::KwExtern) == "extern");
        CHECK(GetTokenSpelling(TokenKind::KwFalse) == "false");
        CHECK(GetTokenSpelling(TokenKind::KwFinal) == "final");
        CHECK(GetTokenSpelling(TokenKind::KwFor) == "for");
        CHECK(GetTokenSpelling(TokenKind::KwIf) == "if");
        CHECK(GetTokenSpelling(TokenKind::KwIn) == "in");
        CHECK(GetTokenSpelling(TokenKind::KwInterface) == "interface");
        CHECK(GetTokenSpelling(TokenKind::KwIs) == "is");
        CHECK(GetTokenSpelling(TokenKind::KwLoop) == "loop");
        CHECK(GetTokenSpelling(TokenKind::KwMatch) == "match");
        CHECK(GetTokenSpelling(TokenKind::KwMove) == "move");
        CHECK(GetTokenSpelling(TokenKind::KwNull) == "null");
        CHECK(GetTokenSpelling(TokenKind::KwOperator) == "operator");
        CHECK(GetTokenSpelling(TokenKind::KwOverride) == "override");
        CHECK(GetTokenSpelling(TokenKind::KwPrivate) == "private");
        CHECK(GetTokenSpelling(TokenKind::KwProtected) == "protected");
        CHECK(GetTokenSpelling(TokenKind::KwPublic) == "public");
        CHECK(GetTokenSpelling(TokenKind::KwReturn) == "return");
        CHECK(GetTokenSpelling(TokenKind::KwSelf) == "self");
        CHECK(GetTokenSpelling(TokenKind::KwStatic) == "static");
        CHECK(GetTokenSpelling(TokenKind::KwStruct) == "struct");
        CHECK(GetTokenSpelling(TokenKind::KwTrue) == "true");
        CHECK(GetTokenSpelling(TokenKind::KwTry) == "try");
        CHECK(GetTokenSpelling(TokenKind::KwType) == "type");
        CHECK(GetTokenSpelling(TokenKind::KwUnion) == "union");
        CHECK(GetTokenSpelling(TokenKind::KwUnsafe) == "unsafe");
        CHECK(GetTokenSpelling(TokenKind::KwUse) == "use");
        CHECK(GetTokenSpelling(TokenKind::KwVirtual) == "virtual");
        CHECK(GetTokenSpelling(TokenKind::KwWhere) == "where");
        CHECK(GetTokenSpelling(TokenKind::KwWhile) == "while");
    }

    TEST_CASE("Boolean and null literals remain lexical keywords") {
        CHECK(IsKeyword(TokenKind::KwTrue));
        CHECK(IsKeyword(TokenKind::KwFalse));
        CHECK(IsKeyword(TokenKind::KwNull));

        CHECK_FALSE(IsLiteral(TokenKind::KwTrue));
        CHECK_FALSE(IsLiteral(TokenKind::KwFalse));
        CHECK_FALSE(IsLiteral(TokenKind::KwNull));
    }

    TEST_CASE("Literal tokens are classified correctly") {
        for (const auto kind : LiteralKinds) {
            CAPTURE(GetTokenName(kind));

            CHECK(IsLiteral(kind));
        }

        CHECK_FALSE(IsLiteral(TokenKind::Identifier));
        CHECK_FALSE(IsLiteral(TokenKind::StringText));
    }

    TEST_CASE("Numeric literal classification is restricted to numeric tokens") {
        for (const auto kind : AllTokenKinds) {
            const bool expected =
                kind == TokenKind::IntegerLiteral || kind == TokenKind::FloatingPointLiteral;

            CAPTURE(GetTokenName(kind));

            CHECK(IsNumericLiteral(kind) == expected);
        }
    }

    TEST_CASE("Operators have fixed spellings") {
        for (const auto kind : OperatorKinds) {
            CAPTURE(GetTokenName(kind));

            CHECK(IsOperator(kind));
            CHECK_FALSE(GetTokenSpelling(kind).empty());
        }
    }

    TEST_CASE("Compound operators preserve their complete spellings") {
        CHECK(GetTokenSpelling(TokenKind::ColonEqual) == ":=");
        CHECK(GetTokenSpelling(TokenKind::EqualEqual) == "==");
        CHECK(GetTokenSpelling(TokenKind::BangEqual) == "!=");
        CHECK(GetTokenSpelling(TokenKind::Spaceship) == "<=>");
        CHECK(GetTokenSpelling(TokenKind::LessLessEqual) == "<<=");
        CHECK(GetTokenSpelling(TokenKind::GreaterGreaterEqual) == ">>=");
        CHECK(GetTokenSpelling(TokenKind::StartStar) == "**");
        CHECK(GetTokenSpelling(TokenKind::StartStarEqual) == "**=");
        CHECK(GetTokenSpelling(TokenKind::Caret) == "^");
        CHECK(GetTokenSpelling(TokenKind::CaretEqual) == "^=");
        CHECK(GetTokenSpelling(TokenKind::QuestionDot) == "?.");
        CHECK(GetTokenSpelling(TokenKind::QuestionQuestion) == "??");
        CHECK(GetTokenSpelling(TokenKind::QuestionQuestionEqual) == "?\?=");
        CHECK(GetTokenSpelling(TokenKind::DotDot) == "..");
        CHECK(GetTokenSpelling(TokenKind::DotDotEqual) == "..=");
    }

    TEST_CASE("Keyword operators remain lexical keywords") {
        CHECK(IsKeyword(TokenKind::KwAs));
        CHECK(IsKeyword(TokenKind::KwIs));
        CHECK(IsKeyword(TokenKind::KwMove));

        CHECK_FALSE(IsOperator(TokenKind::KwAs));
        CHECK_FALSE(IsOperator(TokenKind::KwIs));
        CHECK_FALSE(IsOperator(TokenKind::KwMove));
    }

    TEST_CASE("Exponentiation and bitwise XOR are symbolic operators") {
        CHECK(IsOperator(TokenKind::StartStar));
        CHECK(IsOperator(TokenKind::StartStarEqual));
        CHECK(IsOperator(TokenKind::Caret));
        CHECK(IsOperator(TokenKind::CaretEqual));
    }

    TEST_CASE("Punctuation tokens have fixed spellings") {
        for (const auto kind : PunctuationKinds) {
            CAPTURE(GetTokenName(kind));

            CHECK(IsPunctuation(kind));
            CHECK_FALSE(GetTokenSpelling(kind).empty());
        }
    }

    TEST_CASE("Punctuation preserves its source representation") {
        CHECK(GetTokenSpelling(TokenKind::LeftParen) == "(");
        CHECK(GetTokenSpelling(TokenKind::RightParen) == ")");
        CHECK(GetTokenSpelling(TokenKind::LeftBracket) == "[");
        CHECK(GetTokenSpelling(TokenKind::RightBracket) == "]");
        CHECK(GetTokenSpelling(TokenKind::LeftBrace) == "{");
        CHECK(GetTokenSpelling(TokenKind::RightBrace) == "}");
        CHECK(GetTokenSpelling(TokenKind::Comma) == ",");
        CHECK(GetTokenSpelling(TokenKind::Dot) == ".");
        CHECK(GetTokenSpelling(TokenKind::Colon) == ":");
        CHECK(GetTokenSpelling(TokenKind::Semicolon) == ";");
        CHECK(GetTokenSpelling(TokenKind::At) == "@");
        CHECK(GetTokenSpelling(TokenKind::Dollar) == "$");
        CHECK(GetTokenSpelling(TokenKind::Arrow) == "->");
        CHECK(GetTokenSpelling(TokenKind::FatArrow) == "=>");
    }

    TEST_CASE("Interpolation tokens are classified correctly") {
        for (const auto kind : InterpolationKinds) {
            CAPTURE(GetTokenName(kind));

            CHECK(IsInterpolation(kind));
        }

        CHECK(GetTokenSpelling(TokenKind::InterpolatedStringStart) == "$\"");
        CHECK(GetTokenSpelling(TokenKind::InterpolatedStringEnd) == "\"");
        CHECK(GetTokenSpelling(TokenKind::InterpolationStart) == "{");
        CHECK(GetTokenSpelling(TokenKind::InterpolationEnd) == "}");
    }

    TEST_CASE("Interpolation delimiters remain distinct from ordinary braces") {
        CHECK(TokenKind::InterpolationStart != TokenKind::LeftBrace);
        CHECK(TokenKind::InterpolationEnd != TokenKind::RightBrace);

        CHECK_FALSE(IsPunctuation(TokenKind::InterpolationStart));
        CHECK_FALSE(IsPunctuation(TokenKind::InterpolationEnd));

        CHECK_FALSE(IsInterpolation(TokenKind::LeftBrace));
        CHECK_FALSE(IsInterpolation(TokenKind::RightBrace));

        CHECK(GetTokenSpelling(TokenKind::InterpolationStart)
              == GetTokenSpelling(TokenKind::LeftBrace));

        CHECK(GetTokenSpelling(TokenKind::InterpolationEnd)
              == GetTokenSpelling(TokenKind::RightBrace));
    }

    TEST_CASE("Lexical categories are mutually exclusive") {
        for (const auto kind : AllTokenKinds) {
            CAPTURE(GetTokenName(kind));

            const int categories = IsIdentifier(kind) + IsKeyword(kind) + IsLiteral(kind)
                                   + IsOperator(kind) + IsPunctuation(kind) + IsInterpolation(kind);

            if (kind == TokenKind::Invalid || kind == TokenKind::EndOfFile) {
                CHECK(categories == 0);
            } else {
                CHECK(categories == 1);
            }
        }
    }

    TEST_CASE("Classification supports constant evaluation") {
        static_assert(IsIdentifier(TokenKind::Identifier));
        static_assert(IsIdentifier(TokenKind::Discard));
        static_assert(IsKeyword(TokenKind::KwReturn));
        static_assert(IsLiteral(TokenKind::IntegerLiteral));
        static_assert(IsNumericLiteral(TokenKind::FloatingPointLiteral));
        static_assert(IsOperator(TokenKind::Plus));
        static_assert(IsPunctuation(TokenKind::LeftParen));
        static_assert(IsInterpolation(TokenKind::InterpolationStart));

        static_assert(!IsValidTokenKind(TokenKind::Invalid));
        static_assert(!IsValidTokenKind(TokenKind::Count));
        static_assert(!IsKeyword(TokenKind::Identifier));
        static_assert(!IsNumericLiteral(TokenKind::StringLiteral));
    }
}

} // namespace Moshiro

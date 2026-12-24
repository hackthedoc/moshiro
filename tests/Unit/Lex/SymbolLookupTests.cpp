#include <Moshiro/Lex/SymbolLookup.hpp>
#include <Moshiro/Lex/TokenKind.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <doctest/doctest.h>
#include <string>
#include <string_view>
#include <type_traits>

namespace Moshiro {
namespace {

struct ExpectedSymbol {
    std::string_view spelling;
    TokenKind kind;
};

// clang-format off

constexpr auto ExpectedSymbols = std::array{
    ExpectedSymbol{"+",    TokenKind::Plus},
    ExpectedSymbol{"-",    TokenKind::Minus},
    ExpectedSymbol{"*",    TokenKind::Star},
    ExpectedSymbol{"/",    TokenKind::Slash},
    ExpectedSymbol{"%",    TokenKind::Percent},
    ExpectedSymbol{"**",   TokenKind::StartStar},

    ExpectedSymbol{"++",   TokenKind::PlusPlus},
    ExpectedSymbol{"--",   TokenKind::MinusMinus},

    ExpectedSymbol{"==",   TokenKind::EqualEqual},
    ExpectedSymbol{"!=",   TokenKind::BangEqual},
    ExpectedSymbol{"<",    TokenKind::Less},
    ExpectedSymbol{">",    TokenKind::Greater},
    ExpectedSymbol{"<=",   TokenKind::LessEqual},
    ExpectedSymbol{">=",   TokenKind::GreaterEqual},
    ExpectedSymbol{"<=>",  TokenKind::Spaceship},

    ExpectedSymbol{"&&",   TokenKind::AmpAmp},
    ExpectedSymbol{"||",   TokenKind::PipePipe},
    ExpectedSymbol{"!",    TokenKind::Bang},

    ExpectedSymbol{"&",    TokenKind::Amp},
    ExpectedSymbol{"|",    TokenKind::Pipe},
    ExpectedSymbol{"^",    TokenKind::Caret},
    ExpectedSymbol{"~",    TokenKind::Tilde},
    ExpectedSymbol{"<<",   TokenKind::LessLess},
    ExpectedSymbol{">>",   TokenKind::GreaterGreater},

    ExpectedSymbol{":=",   TokenKind::ColonEqual},
    ExpectedSymbol{"=",    TokenKind::Equal},
    ExpectedSymbol{"+=",   TokenKind::PlusEqual},
    ExpectedSymbol{"-=",   TokenKind::MinusEqual},
    ExpectedSymbol{"*=",   TokenKind::StarEqual},
    ExpectedSymbol{"/=",   TokenKind::SlashEqual},
    ExpectedSymbol{"%=",   TokenKind::PercentEqual},
    ExpectedSymbol{"**=",  TokenKind::StartStarEqual},
    ExpectedSymbol{"&=",   TokenKind::AmpEqual},
    ExpectedSymbol{"|=",   TokenKind::PipeEqual},
    ExpectedSymbol{"^=",   TokenKind::CaretEqual},
    ExpectedSymbol{"<<=",  TokenKind::LessLessEqual},
    ExpectedSymbol{">>=",  TokenKind::GreaterGreaterEqual},
    ExpectedSymbol{"?\?=", TokenKind::QuestionQuestionEqual},

    ExpectedSymbol{"?.",   TokenKind::QuestionDot},
    ExpectedSymbol{"??",   TokenKind::QuestionQuestion},

    ExpectedSymbol{"..",   TokenKind::DotDot},
    ExpectedSymbol{"..=",  TokenKind::DotDotEqual},

    ExpectedSymbol{"(",    TokenKind::LeftParen},
    ExpectedSymbol{")",    TokenKind::RightParen},
    ExpectedSymbol{"[",    TokenKind::LeftBracket},
    ExpectedSymbol{"]",    TokenKind::RightBracket},
    ExpectedSymbol{"{",    TokenKind::LeftBrace},
    ExpectedSymbol{"}",    TokenKind::RightBrace},
    ExpectedSymbol{",",    TokenKind::Comma},
    ExpectedSymbol{".",    TokenKind::Dot},
    ExpectedSymbol{":",    TokenKind::Colon},
    ExpectedSymbol{";",    TokenKind::Semicolon},
    ExpectedSymbol{"@",    TokenKind::At},
    ExpectedSymbol{"$",    TokenKind::Dollar},
    ExpectedSymbol{"->",   TokenKind::Arrow},
    ExpectedSymbol{"=>",   TokenKind::FatArrow},
};

// clang-format on

constexpr std::string_view SymbolAlphabet = "+-*/%^=!<>&|~:?.()[]{},;@$";

static_assert(ExpectedSymbols.size() == 56);
static_assert(SymbolAlphabet.size() == 26);

[[nodiscard]]
constexpr SymbolMatch ReferenceLookup(std::string_view source) noexcept {
    SymbolMatch best{};

    for (const auto& symbol : ExpectedSymbols) {
        if (symbol.spelling.size() <= best.length) {
            continue;
        }

        if (source.starts_with(symbol.spelling)) {
            best = SymbolMatch{symbol.kind, static_cast<std::uint8_t>(symbol.spelling.size())};
        }
    }

    return best;
}

void CheckMatch(std::string_view source, TokenKind expectedKind, std::uint8_t expectedLength) {
    CAPTURE(source);

    const auto match = LookupSymbol(source);

    CHECK(match.IsValid());
    CHECK(static_cast<bool>(match));
    CHECK(match.kind == expectedKind);
    CHECK(static_cast<unsigned>(match.length) == static_cast<unsigned>(expectedLength));
}

void CheckNoMatch(std::string_view source) {
    CAPTURE(source);

    const auto match = LookupSymbol(source);

    CHECK_FALSE(match.IsValid());
    CHECK_FALSE(static_cast<bool>(match));

    CHECK(match.kind == TokenKind::Invalid);
    CHECK(match.length == 0);
}

void CheckAgainstReference(std::string_view source) {
    const auto expected = ReferenceLookup(source);
    const auto actual = LookupSymbol(source);

    CAPTURE(source);
    CAPTURE(GetTokenName(expected.kind));
    CAPTURE(GetTokenName(actual.kind));

    CHECK(actual.kind == expected.kind);

    CHECK(static_cast<unsigned>(actual.length) == static_cast<unsigned>(expected.length));
}

} // namespace

TEST_SUITE("Lex.SymbolLookup") {
    TEST_CASE("Symbol matches retain their compact representation") {
        static_assert(sizeof(SymbolMatch) == 2);
        static_assert(std::is_trivially_copyable_v<SymbolMatch>);
        static_assert(std::is_standard_layout_v<SymbolMatch>);
    }

    TEST_CASE("Default symbol matches are invalid") {
        constexpr SymbolMatch match{};

        CHECK(match.kind == TokenKind::Invalid);
        CHECK(match.length == 0);

        CHECK_FALSE(match.IsValid());
        CHECK_FALSE(static_cast<bool>(match));
    }

    TEST_CASE("A valid symbol requires a nonzero length") {
        constexpr SymbolMatch match{TokenKind::Plus, 0};

        CHECK_FALSE(match.IsValid());
        CHECK_FALSE(static_cast<bool>(match));
    }

    TEST_CASE("An invalid token kind cannot represent a valid symbol") {
        constexpr SymbolMatch match{TokenKind::Invalid, 1};

        CHECK_FALSE(match.IsValid());
        CHECK_FALSE(static_cast<bool>(match));
    }

    TEST_CASE("Every symbolic token is recognized") {
        for (const auto& symbol : ExpectedSymbols) {
            CheckMatch(
                symbol.spelling, symbol.kind, static_cast<std::uint8_t>(symbol.spelling.size()));
        }
    }

    TEST_CASE("Symbol spellings agree with token metadata") {
        for (const auto& symbol : ExpectedSymbols) {
            CAPTURE(symbol.spelling);

            CHECK(GetTokenSpelling(symbol.kind) == symbol.spelling);
        }
    }

    TEST_CASE("Symbol inventory covers operators and punctuation") {
        std::size_t operators = 0;
        std::size_t punctuation = 0;

        for (const auto& symbol : ExpectedSymbols) {
            CAPTURE(symbol.spelling);

            const bool isOperator = IsOperator(symbol.kind);
            const bool isPunctuation = IsPunctuation(symbol.kind);

            CHECK(isOperator != isPunctuation);

            operators += isOperator;
            punctuation += isPunctuation;
        }

        CHECK(operators == 42);
        CHECK(punctuation == 14);
    }

    TEST_CASE("Every symbol is recognized before trailing identifier characters") {
        for (const auto& symbol : ExpectedSymbols) {
            const std::string source = std::string{symbol.spelling} + "value";

            CheckMatch(source, symbol.kind, static_cast<std::uint8_t>(symbol.spelling.size()));
        }
    }
    TEST_CASE("Arithmetic operators use longest-match recognition") {
        CheckMatch("+", TokenKind::Plus, 1);
        CheckMatch("++", TokenKind::PlusPlus, 2);
        CheckMatch("+++", TokenKind::PlusPlus, 2);
        CheckMatch("+=", TokenKind::PlusEqual, 2);

        CheckMatch("-", TokenKind::Minus, 1);
        CheckMatch("--", TokenKind::MinusMinus, 2);
        CheckMatch("---", TokenKind::MinusMinus, 2);
        CheckMatch("-=", TokenKind::MinusEqual, 2);

        CheckMatch("*", TokenKind::Star, 1);
        CheckMatch("**", TokenKind::StartStar, 2);
        CheckMatch("**=", TokenKind::StartStarEqual, 3);
        CheckMatch("***", TokenKind::StartStar, 2);
        CheckMatch("****", TokenKind::StartStar, 2);
        CheckMatch("***=", TokenKind::StartStar, 2);
        CheckMatch("**==", TokenKind::StartStarEqual, 3);
        CheckMatch("*=", TokenKind::StarEqual, 2);
        CheckMatch("/=", TokenKind::SlashEqual, 2);
    }

    TEST_CASE("Comparison and shift operators use longest-match recognition") {
        CheckMatch("<", TokenKind::Less, 1);
        CheckMatch("<=", TokenKind::LessEqual, 2);
        CheckMatch("<=>", TokenKind::Spaceship, 3);

        CheckMatch("<<", TokenKind::LessLess, 2);
        CheckMatch("<<=", TokenKind::LessLessEqual, 3);
        CheckMatch("<<<", TokenKind::LessLess, 2);

        CheckMatch(">", TokenKind::Greater, 1);
        CheckMatch(">=", TokenKind::GreaterEqual, 2);
        CheckMatch(">>", TokenKind::GreaterGreater, 2);
        CheckMatch(">>=", TokenKind::GreaterGreaterEqual, 3);
        CheckMatch(">>>", TokenKind::GreaterGreater, 2);
    }

    TEST_CASE("Comparison operators stop at the longest complete match") {
        CheckMatch("<==", TokenKind::LessEqual, 2);
        CheckMatch("<=>=", TokenKind::Spaceship, 3);
        CheckMatch("===", TokenKind::EqualEqual, 2);
        CheckMatch("!==", TokenKind::BangEqual, 2);
        CheckMatch(">==", TokenKind::GreaterEqual, 2);
    }

    TEST_CASE("Logical and bitwise operators remain distinguishable") {
        CheckMatch("^", TokenKind::Caret, 1);
        CheckMatch("^=", TokenKind::CaretEqual, 2);
        CheckMatch("^^", TokenKind::Caret, 1);
        CheckMatch("^==", TokenKind::CaretEqual, 2);

        CheckMatch("&", TokenKind::Amp, 1);
        CheckMatch("&&", TokenKind::AmpAmp, 2);
        CheckMatch("&&&", TokenKind::AmpAmp, 2);
        CheckMatch("&=", TokenKind::AmpEqual, 2);

        CheckMatch("|", TokenKind::Pipe, 1);
        CheckMatch("||", TokenKind::PipePipe, 2);
        CheckMatch("|||", TokenKind::PipePipe, 2);
        CheckMatch("|=", TokenKind::PipeEqual, 2);

        CheckMatch("!", TokenKind::Bang, 1);
        CheckMatch("!=", TokenKind::BangEqual, 2);
        CheckMatch("~", TokenKind::Tilde, 1);
    }

    TEST_CASE("Declaration and arrow operators remain distinguishable") {
        CheckMatch(":", TokenKind::Colon, 1);
        CheckMatch(":=", TokenKind::ColonEqual, 2);
        CheckMatch("::", TokenKind::Colon, 1);

        CheckMatch("->", TokenKind::Arrow, 2);
        CheckMatch("=>", TokenKind::FatArrow, 2);
        CheckMatch("->>", TokenKind::Arrow, 2);
        CheckMatch("=>>", TokenKind::FatArrow, 2);
    }

    TEST_CASE("Range and member access operators remain distinguishable") {
        CheckMatch(".", TokenKind::Dot, 1);
        CheckMatch("..", TokenKind::DotDot, 2);
        CheckMatch("..=", TokenKind::DotDotEqual, 3);

        CheckMatch("...", TokenKind::DotDot, 2);
        CheckMatch("....", TokenKind::DotDot, 2);
        CheckMatch("..=10", TokenKind::DotDotEqual, 3);

        CheckMatch(".5", TokenKind::Dot, 1);
        CheckMatch(".member", TokenKind::Dot, 1);
    }

    TEST_CASE("Optional operators require complete spellings") {
        CheckNoMatch("?");
        CheckNoMatch("?x");
        CheckNoMatch("?=");
        CheckNoMatch("? ");

        CheckMatch("?.", TokenKind::QuestionDot, 2);
        CheckMatch("??", TokenKind::QuestionQuestion, 2);
        CheckMatch("?\?=", TokenKind::QuestionQuestionEqual, 3);

        CheckMatch("?.member", TokenKind::QuestionDot, 2);
        CheckMatch("??value", TokenKind::QuestionQuestion, 2);
        CheckMatch("?\?=value", TokenKind::QuestionQuestionEqual, 3);
    }

    TEST_CASE("Whitespace prevents compound symbol recognition") {
        CheckMatch("+ +", TokenKind::Plus, 1);
        CheckMatch("- >", TokenKind::Minus, 1);
        CheckMatch("< =", TokenKind::Less, 1);
        CheckMatch("> >", TokenKind::Greater, 1);
        CheckMatch(". .", TokenKind::Dot, 1);
        CheckMatch(": =", TokenKind::Colon, 1);

        CheckNoMatch("? ?");
    }
    TEST_CASE("Word-based operators are excluded from symbolic lookup") {
        CheckNoMatch("xor");
        CheckNoMatch("xor=");
        CheckNoMatch("xor=mask");

        CheckNoMatch("as");
        CheckNoMatch("is");
        CheckNoMatch("move");
    }

    TEST_CASE("Comment recognition remains a lexer responsibility") {
        CheckMatch("//", TokenKind::Slash, 1);
        CheckMatch("///", TokenKind::Slash, 1);
        CheckMatch("/*", TokenKind::Slash, 1);
        CheckMatch("/**/", TokenKind::Slash, 1);
        CheckMatch("*/", TokenKind::Star, 1);
    }

    TEST_CASE("Compound lexical introducers retain their punctuation prefixes") {
        CheckMatch("@\"name\"", TokenKind::At, 1);
        CheckMatch("@Packed", TokenKind::At, 1);
        CheckMatch("$\"Hello\"", TokenKind::Dollar, 1);
    }

    TEST_CASE("Words and numbers do not match symbolic tokens") {
        CheckNoMatch("health");
        CheckNoMatch("return");
        CheckNoMatch("_");
        CheckNoMatch("_internal");
        CheckNoMatch("123");
        CheckNoMatch("3.14");
        CheckNoMatch("0xFF");
    }

    TEST_CASE("Unsupported punctuation does not produce a match") {
        CheckNoMatch("#");
        CheckNoMatch("\\");
        CheckNoMatch("'");
        CheckNoMatch("\"");
        CheckNoMatch("`");
    }
    TEST_CASE("Empty source does not produce a symbol") {
        CheckNoMatch("");
        CheckNoMatch(std::string_view{});
    }

    TEST_CASE("Non-ASCII bytes do not index the ASCII root table") {
        for (int value = 128; value <= 255; ++value) {
            CAPTURE(value);

            const std::string source(1, static_cast<char>(value));

            CheckNoMatch(source);
        }
    }

    TEST_CASE("Unicode source prefixes do not match symbols") {
        CheckNoMatch("\xC3\xA9");
        CheckNoMatch("\xE2\x82\xAC");
        CheckNoMatch("\xF0\x9F\x8D\x84");
    }

    TEST_CASE("Valid symbols preceding Unicode retain their match") {
        CheckMatch("+\xC3\xA9", TokenKind::Plus, 1);

        CheckMatch("<<\xF0\x9F\x8D\x84", TokenKind::LessLess, 2);
    }

    TEST_CASE("Input boundaries prevent reading a longer operator") {
        constexpr std::string_view source = "<<=";

        CheckMatch(source.substr(0, 1), TokenKind::Less, 1);
        CheckMatch(source.substr(0, 2), TokenKind::LessLess, 2);
        CheckMatch(source.substr(0, 3), TokenKind::LessLessEqual, 3);
    }

    TEST_CASE("Incomplete optional operator remains invalid at a view boundary") {
        constexpr std::string_view source = "?\?=";

        CheckNoMatch(source.substr(0, 1));

        CheckMatch(source.substr(0, 2), TokenKind::QuestionQuestion, 2);

        CheckMatch(source.substr(0, 3), TokenKind::QuestionQuestionEqual, 3);
    }

    TEST_CASE("Non-null-terminated views are supported") {
        constexpr std::array<char, 3> bytes{'<', '=', '>'};

        const std::string_view source{bytes.data(), bytes.size()};

        CheckMatch(source, TokenKind::Spaceship, 3);
    }

    TEST_CASE("Embedded null bytes terminate symbolic matching") {
        constexpr std::string_view leadingNull{"\0+", 2};
        constexpr std::string_view middleNull{"+\0=", 3};

        CheckNoMatch(leadingNull);
        CheckMatch(middleNull, TokenKind::Plus, 1);
    }

    TEST_CASE("Long input does not affect prefix recognition") {
        const std::string source = std::string{">>="} + std::string(100'000, 'a');

        CheckMatch(source, TokenKind::GreaterGreaterEqual, 3);
    }

    TEST_CASE("Symbol lookup is noexcept") {
        static_assert(noexcept(LookupSymbol("")));
        static_assert(noexcept(LookupSymbol("<<=")));
    }
    TEST_CASE("Every possible input byte agrees with the reference scanner") {
        for (int value = 0; value <= 255; ++value) {
            CAPTURE(value);

            const char character = static_cast<char>(value);

            const std::string_view source{&character, 1};

            CheckAgainstReference(source);
        }
    }
    TEST_CASE("Every two-character symbolic sequence agrees with the reference scanner") {
        std::array<char, 2> bytes{};

        std::size_t combinations = 0;

        for (const char first : SymbolAlphabet) {
            bytes[0] = first;

            for (const char second : SymbolAlphabet) {
                bytes[1] = second;

                const std::string_view source{bytes.data(), bytes.size()};

                CheckAgainstReference(source);

                ++combinations;
            }
        }

        CHECK(combinations == 676);
    }
    TEST_CASE("Every three-character symbolic sequence agrees with the reference scanner") {
        std::array<char, 3> bytes{};

        std::size_t combinations = 0;

        for (const char first : SymbolAlphabet) {
            bytes[0] = first;

            for (const char second : SymbolAlphabet) {
                bytes[1] = second;

                for (const char third : SymbolAlphabet) {
                    bytes[2] = third;

                    const std::string_view source{bytes.data(), bytes.size()};

                    CheckAgainstReference(source);

                    ++combinations;
                }
            }
        }

        CHECK(combinations == 17'576);
    }
    TEST_CASE("Adjacent symbolic spellings agree with longest-match recognition") {
        std::size_t combinations = 0;

        for (const auto& first : ExpectedSymbols) {
            for (const auto& second : ExpectedSymbols) {
                const std::string source =
                    std::string{first.spelling} + std::string{second.spelling};

                CheckAgainstReference(source);

                ++combinations;
            }
        }

        CHECK(combinations == 3'136);
    }
}

} // namespace Moshiro

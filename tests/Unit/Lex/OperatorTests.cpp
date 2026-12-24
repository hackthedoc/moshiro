#include <Moshiro/Diagnostics/DiagnosticID.hpp>

#include "LexerFixture.hpp"

#include <array>
#include <cstdint>
#include <doctest/doctest.h>
#include <string>


namespace Moshiro {

TEST_SUITE("Lex.Operator") {
    TEST_CASE_FIXTURE(LexerFixture, "Every operator produces its declared token kind") {
        constexpr auto operators = std::array{
#define MOSHIRO_OPERATOR(Name, Spelling) TokenKind::Name,
#include <Moshiro/Lex/TokenKinds.def>
        };

        REQUIRE(operators.size() == 42);

        for (const auto kind : operators) {
            const auto spelling = GetTokenSpelling(kind);

            CAPTURE(spelling);

            auto lexer = CreateLexer(std::string{spelling});

            const Token token = lexer.NextToken();

            CheckToken(token, kind, spelling, 0);

            CHECK(token.IsValid());
            CHECK(IsOperator(token.GetKind()));

            CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(spelling.size()));

            CHECK_FALSE(diagnostics.HasErrors());
        }
    }

    TEST_CASE_FIXTURE(LexerFixture, "Arithmetic operators are recognized") {
        auto lexer = CreateLexer("+ - * / % **");

        CheckTokenSequence(lexer, {
                                      TokenKind::Plus,
                                      TokenKind::Minus,
                                      TokenKind::Star,
                                      TokenKind::Slash,
                                      TokenKind::Percent,
                                      TokenKind::StartStar,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Increment and decrement operators are recognized") {
        auto lexer = CreateLexer("value++ other--");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::PlusPlus,
                                      TokenKind::Identifier,
                                      TokenKind::MinusMinus,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Comparison operators are recognized") {
        auto lexer = CreateLexer("== != < > <= >= <=>");

        CheckTokenSequence(lexer, {
                                      TokenKind::EqualEqual,
                                      TokenKind::BangEqual,
                                      TokenKind::Less,
                                      TokenKind::Greater,
                                      TokenKind::LessEqual,
                                      TokenKind::GreaterEqual,
                                      TokenKind::Spaceship,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Logical operators are recognized") {
        auto lexer = CreateLexer("a&&b||!c");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::AmpAmp,
                                      TokenKind::Identifier,
                                      TokenKind::PipePipe,
                                      TokenKind::Bang,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Bitwise operators are recognized") {
        auto lexer = CreateLexer("& | ^ ~ << >>");

        CheckTokenSequence(lexer, {
                                      TokenKind::Amp,
                                      TokenKind::Pipe,
                                      TokenKind::Caret,
                                      TokenKind::Tilde,
                                      TokenKind::LessLess,
                                      TokenKind::GreaterGreater,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Declaration and assignment operators are recognized") {
        auto lexer = CreateLexer(":= = += -= *= /= %= **= &= |= ^= <<= >>= ?\?=");

        CheckTokenSequence(lexer, {
                                      TokenKind::ColonEqual,
                                      TokenKind::Equal,
                                      TokenKind::PlusEqual,
                                      TokenKind::MinusEqual,
                                      TokenKind::StarEqual,
                                      TokenKind::SlashEqual,
                                      TokenKind::PercentEqual,
                                      TokenKind::StartStarEqual,
                                      TokenKind::AmpEqual,
                                      TokenKind::PipeEqual,
                                      TokenKind::CaretEqual,
                                      TokenKind::LessLessEqual,
                                      TokenKind::GreaterGreaterEqual,
                                      TokenKind::QuestionQuestionEqual,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Optional operators are recognized") {
        auto lexer = CreateLexer("player?.Name ?? fallback");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::QuestionDot,
                                      TokenKind::Identifier,
                                      TokenKind::QuestionQuestion,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Null coalescing assignment is recognized") {
        auto lexer = CreateLexer("value?\?=fallback");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::QuestionQuestionEqual,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Range operators are recognized") {
        auto lexer = CreateLexer("[start..end] [start..=end]");

        CheckTokenSequence(lexer, {
                                      TokenKind::LeftBracket,
                                      TokenKind::Identifier,
                                      TokenKind::DotDot,
                                      TokenKind::Identifier,
                                      TokenKind::RightBracket,

                                      TokenKind::LeftBracket,
                                      TokenKind::Identifier,
                                      TokenKind::DotDotEqual,
                                      TokenKind::Identifier,
                                      TokenKind::RightBracket,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unbracketed ranges remain lexically valid") {
        auto lexer = CreateLexer("start..end");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::DotDot,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unary and binary operators share token kinds") {
        auto lexer = CreateLexer("a*b *pointer &value a&b");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::Star,
                                      TokenKind::Identifier,

                                      TokenKind::Star,
                                      TokenKind::Identifier,

                                      TokenKind::Amp,
                                      TokenKind::Identifier,

                                      TokenKind::Identifier,
                                      TokenKind::Amp,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Adjacent plus operators use maximal munch") {
        auto lexer = CreateLexer("a+++b");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::PlusPlus,
                                      TokenKind::Plus,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Adjacent minus operators use maximal munch") {
        auto lexer = CreateLexer("a---b");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::MinusMinus,
                                      TokenKind::Minus,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Adjacent stars form one exponentiation token") {
        auto lexer = CreateLexer("a**b");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::StartStar,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Three consecutive periods produce a range and a period") {
        auto lexer = CreateLexer("a...b");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::DotDot,
                                      TokenKind::Dot,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Whitespace prevents operator merging") {
        auto lexer = CreateLexer("+ + - - < = > > : =");

        CheckTokenSequence(lexer, {
                                      TokenKind::Plus,
                                      TokenKind::Plus,
                                      TokenKind::Minus,
                                      TokenKind::Minus,
                                      TokenKind::Less,
                                      TokenKind::Equal,
                                      TokenKind::Greater,
                                      TokenKind::Greater,
                                      TokenKind::Colon,
                                      TokenKind::Equal,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comments prevent operator merging") {
        auto lexer = CreateLexer("+/**/+ </**/= ^/**/= */**/*");

        CheckTokenSequence(lexer, {
                                      TokenKind::Plus,
                                      TokenKind::Plus,
                                      TokenKind::Less,
                                      TokenKind::Equal,
                                      TokenKind::Caret,
                                      TokenKind::Equal,
                                      TokenKind::Star,
                                      TokenKind::Star,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line endings prevent operator merging") {
        auto lexer = CreateLexer("+\n+");

        CheckToken(lexer.NextToken(), TokenKind::Plus, "+", 0);

        CheckToken(lexer.NextToken(), TokenKind::Plus, "+", 2, TokenFlags::LeadingNewline);

        CheckEOF(lexer.NextToken(), 3);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Double dereference preserves the double-star token") {
        auto lexer = CreateLexer("**pointer");

        CheckTokenSequence(lexer, {
                                      TokenKind::StartStar,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Triple dereference uses longest match") {
        auto lexer = CreateLexer("***pointer");

        CheckTokenSequence(lexer, {
                                      TokenKind::StartStar,
                                      TokenKind::Star,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Four stars form two double-star tokens") {
        auto lexer = CreateLexer("****pointer");

        CheckTokenSequence(lexer, {
                                      TokenKind::StartStar,
                                      TokenKind::StartStar,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Pointer types preserve the double-star token") {
        auto lexer = CreateLexer("pointer: **Player");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::Colon,
                                      TokenKind::StartStar,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Whitespace separates multiplication from dereference") {
        auto lexer = CreateLexer("a * *pointer");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::Star,
                                      TokenKind::Star,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Exponentiation may precede a dereference") {
        auto lexer = CreateLexer("a***pointer");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::StartStar,
                                      TokenKind::Star,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Exponentiation and XOR remain distinct") {
        auto lexer = CreateLexer("result := root ** exponent ^ mask");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::ColonEqual,
                                      TokenKind::Identifier,
                                      TokenKind::StartStar,
                                      TokenKind::Identifier,
                                      TokenKind::Caret,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Bitwise XOR assignment is recognized") {
        auto lexer = CreateLexer("flags^=mask");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::CaretEqual,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Exponentiation assignment preserves its source range") {
        auto lexer = CreateLexer("root**=exponent");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "root", 0);
        CheckToken(lexer.NextToken(), TokenKind::StartStarEqual, "**=", 4);
        CheckToken(lexer.NextToken(), TokenKind::Identifier, "exponent", 7);
        CheckEOF(lexer.NextToken(), 15);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Division remains distinct from comments") {
        auto lexer = CreateLexer("a/b /* comment */ c/=d");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::Slash,
                                      TokenKind::Identifier,
                                      TokenKind::Identifier,
                                      TokenKind::SlashEqual,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unexpected question marks preserve subsequent tokens") {
        auto lexer = CreateLexer("?value");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "?", 0);
        CheckToken(lexer.NextToken(), TokenKind::Identifier, "value", 1);

        CheckEOF(lexer.NextToken(), 6);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::UnexpectedCharacter);
        CHECK(errors[0].GetLocation().GetOffset() == 0);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Compound operators preserve exact source ranges") {
        auto lexer = CreateLexer("flags<<=amount");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "flags", 0);

        CheckToken(lexer.NextToken(), TokenKind::LessLessEqual, "<<=", 5);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "amount", 8);

        CheckEOF(lexer.NextToken(), 14);

        CHECK_FALSE(diagnostics.HasErrors());
    }
}

} // namespace Moshiro

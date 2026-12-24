#include "LexerFixture.hpp"

#include <doctest/doctest.h>

namespace Moshiro {

TEST_SUITE("Lex.Integration") {
    TEST_CASE_FIXTURE(LexerFixture, "Structure declaration with a method") {
        auto lexer = CreateLexer(R"mosh(
/// Represents a player.
public struct Player {
    Health: int

    GetHealth() -> int {
        return self.Health
    }
}
)mosh");

        CheckTokenSequence(lexer, {
                                      TokenKind::KwPublic,
                                      TokenKind::KwStruct,
                                      TokenKind::Identifier,
                                      TokenKind::LeftBrace,

                                      TokenKind::Identifier,
                                      TokenKind::Colon,
                                      TokenKind::Identifier,

                                      TokenKind::Identifier,
                                      TokenKind::LeftParen,
                                      TokenKind::RightParen,
                                      TokenKind::Arrow,
                                      TokenKind::Identifier,
                                      TokenKind::LeftBrace,

                                      TokenKind::KwReturn,
                                      TokenKind::KwSelf,
                                      TokenKind::Dot,
                                      TokenKind::Identifier,

                                      TokenKind::RightBrace,
                                      TokenKind::RightBrace,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Function declaration with arithmetic expression") {
        auto lexer = CreateLexer(R"mosh(
Add(a: int, b: int) -> int {
    return a + b
}
)mosh");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::LeftParen,

                                      TokenKind::Identifier,
                                      TokenKind::Colon,
                                      TokenKind::Identifier,

                                      TokenKind::Comma,

                                      TokenKind::Identifier,
                                      TokenKind::Colon,
                                      TokenKind::Identifier,

                                      TokenKind::RightParen,
                                      TokenKind::Arrow,
                                      TokenKind::Identifier,
                                      TokenKind::LeftBrace,

                                      TokenKind::KwReturn,
                                      TokenKind::Identifier,
                                      TokenKind::Plus,
                                      TokenKind::Identifier,

                                      TokenKind::RightBrace,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Control flow with logical expressions") {
        auto lexer = CreateLexer(R"mosh(
if isAlive && !isStunned {
    player.Update()
} else {
    return
}
)mosh");

        CheckTokenSequence(lexer, {
                                      TokenKind::KwIf,
                                      TokenKind::Identifier,
                                      TokenKind::AmpAmp,
                                      TokenKind::Bang,
                                      TokenKind::Identifier,
                                      TokenKind::LeftBrace,

                                      TokenKind::Identifier,
                                      TokenKind::Dot,
                                      TokenKind::Identifier,
                                      TokenKind::LeftParen,
                                      TokenKind::RightParen,

                                      TokenKind::RightBrace,
                                      TokenKind::KwElse,
                                      TokenKind::LeftBrace,
                                      TokenKind::KwReturn,
                                      TokenKind::RightBrace,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Optional member access and null coalescing") {
        auto lexer = CreateLexer(R"mosh(
name := application?.CurrentUser?.Name ?? fallback
)mosh");

        CheckTokenSequence(lexer, {
                                      TokenKind::Identifier,
                                      TokenKind::ColonEqual,
                                      TokenKind::Identifier,
                                      TokenKind::QuestionDot,
                                      TokenKind::Identifier,
                                      TokenKind::QuestionDot,
                                      TokenKind::Identifier,
                                      TokenKind::QuestionQuestion,
                                      TokenKind::Identifier,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Range iteration with a single-statement body") {
        auto lexer = CreateLexer(R"mosh(
for index in [start..=end]: Process(index)
)mosh");

        CheckTokenSequence(lexer, {
                                      TokenKind::KwFor,
                                      TokenKind::Identifier,
                                      TokenKind::KwIn,
                                      TokenKind::LeftBracket,
                                      TokenKind::Identifier,
                                      TokenKind::DotDotEqual,
                                      TokenKind::Identifier,
                                      TokenKind::RightBracket,
                                      TokenKind::Colon,
                                      TokenKind::Identifier,
                                      TokenKind::LeftParen,
                                      TokenKind::Identifier,
                                      TokenKind::RightParen,
                                  });

        CHECK_FALSE(diagnostics.HasErrors());
    }
}

} // namespace Moshiro

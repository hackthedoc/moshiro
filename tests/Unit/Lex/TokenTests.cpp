#include "Moshiro/Basic/SourceManager.hpp"
#include "Moshiro/Lex/Token.hpp"

#include <cstdint>
#include <doctest/doctest.h>
#include <limits>
#include <string>
#include <type_traits>


namespace Moshiro {

TEST_SUITE("Lex.Token") {
    TEST_CASE("Tokens retain their compact representation") {
        static_assert(sizeof(Token) == 16);
        static_assert(std::is_trivially_copyable_v<Token>);
        static_assert(std::is_standard_layout_v<Token>);
        static_assert(std::is_trivially_destructible_v<Token>);
    }

    TEST_CASE("Default constructed tokens are invalid") {
        const Token token;

        CHECK(token.GetKind() == TokenKind::Invalid);
        CHECK(token.GetFlags() == TokenFlags::None);
        CHECK(token.GetLength() == 0);

        CHECK_FALSE(token.GetRange().IsValid());
        CHECK_FALSE(token.GetLocation().IsValid());
        CHECK_FALSE(token.IsValid());
        CHECK_FALSE(static_cast<bool>(token));
        CHECK_FALSE(token.IsEOF());
        CHECK_FALSE(token.HasLeadingSpace());
        CHECK_FALSE(token.HasLeadingNewline());
    }

    TEST_CASE("Construction preserves token metadata") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "health := 100");

        REQUIRE(file.has_value());

        const SourceLocation location{*file, 0};
        const SourceRange range{location, 6};

        const Token token{TokenKind::Identifier, range};

        CHECK(token.GetKind() == TokenKind::Identifier);
        CHECK(token.GetRange() == range);
        CHECK(token.GetLocation() == location);
        CHECK(token.GetEnd() == range.GetEnd());
        CHECK(token.GetLength() == 6);
        CHECK(token.GetFlags() == TokenFlags::None);

        CHECK(token.IsValid());
        CHECK(static_cast<bool>(token));
        CHECK_FALSE(token.IsEOF());
    }

    TEST_CASE("Tokens preserve nonzero source offsets") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "health := 100");

        REQUIRE(file.has_value());

        const Token token{TokenKind::IntegerLiteral, SourceRange{SourceLocation{*file, 10}, 3}};

        CHECK(token.GetLocation().GetOffset() == 10);
        CHECK(token.GetEnd().GetOffset() == 13);
        CHECK(token.GetLength() == 3);

        CHECK(token.GetLocation().GetFileID() == *file);
        CHECK(token.GetEnd().GetFileID() == *file);
    }

    TEST_CASE("Token source ranges are half-open") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "health := 100");

        REQUIRE(file.has_value());

        const Token token{TokenKind::Identifier, SourceRange{SourceLocation{*file, 0}, 6}};

        CHECK(token.GetRange().Contains(SourceLocation{*file, 0}));
        CHECK(token.GetRange().Contains(SourceLocation{*file, 5}));
        CHECK_FALSE(token.GetRange().Contains(SourceLocation{*file, 6}));
    }

    TEST_CASE("Source manager retrieves the original token spelling") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "health := 100");

        REQUIRE(file.has_value());

        const Token identifier{TokenKind::Identifier, SourceRange{SourceLocation{*file, 0}, 6}};

        const Token declaration{TokenKind::ColonEqual, SourceRange{SourceLocation{*file, 7}, 2}};

        const Token literal{TokenKind::IntegerLiteral, SourceRange{SourceLocation{*file, 10}, 3}};

        const auto identifierText = sources.GetText(identifier.GetRange());
        const auto declarationText = sources.GetText(declaration.GetRange());
        const auto literalText = sources.GetText(literal.GetRange());

        REQUIRE(identifierText.has_value());
        REQUIRE(declarationText.has_value());
        REQUIRE(literalText.has_value());

        CHECK(*identifierText == "health");
        CHECK(*declarationText == ":=");
        CHECK(*literalText == "100");
    }

    TEST_CASE("Numeric tokens preserve their original spelling") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "0xDEAD_BEEF");

        REQUIRE(file.has_value());

        const Token token{TokenKind::IntegerLiteral, SourceRange{SourceLocation{*file, 0}, 11}};

        const auto text = sources.GetText(token.GetRange());

        REQUIRE(text.has_value());

        CHECK(*text == "0xDEAD_BEEF");
        CHECK(token.GetLength() == 11);
    }

    TEST_CASE("String tokens preserve escape sequences and delimiters") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", R"("Hello\nWorld")");

        REQUIRE(file.has_value());

        const Token token{TokenKind::StringLiteral, SourceRange{SourceLocation{*file, 0}, 14}};

        const auto text = sources.GetText(token.GetRange());

        REQUIRE(text.has_value());

        CHECK(*text == R"("Hello\nWorld")");
        CHECK(token.GetLength() == 14);
    }

    TEST_CASE("UTF-8 token lengths are measured in bytes") {
        SourceManager sources;

        // U+00E9 encoded as two UTF-8 bytes, enclosed in double quotes.
        const auto file = sources.AddBuffer("main.mosh", "\"\xC3\xA9\"");

        REQUIRE(file.has_value());

        const Token token{TokenKind::StringLiteral, SourceRange{SourceLocation{*file, 0}, 4}};

        const auto text = sources.GetText(token.GetRange());

        REQUIRE(text.has_value());

        CHECK(*text == "\"\xC3\xA9\"");
        CHECK(token.GetLength() == 4);
        CHECK(token.GetEnd().GetOffset() == 4);
    }

    TEST_CASE("Token lengths support more than sixteen bits") {
        SourceManager sources;

        constexpr std::uint32_t length = 100'000;

        const auto file = sources.AddBuffer("generated.mosh", std::string(length, 'a'));

        REQUIRE(file.has_value());

        const Token token{TokenKind::Identifier, SourceRange{SourceLocation{*file, 0}, length}};

        CHECK(token.IsValid());
        CHECK(token.GetLength() == length);
        CHECK(token.GetEnd().GetOffset() == length);
        CHECK(sources.IsValid(token.GetRange()));

        const auto text = sources.GetText(token.GetRange());

        REQUIRE(text.has_value());

        CHECK(text->size() == length);
    }

    TEST_CASE("Is and IsNot compare token kinds") {
        const Token token{TokenKind::KwReturn, SourceRange{}};

        CHECK(token.Is(TokenKind::KwReturn));
        CHECK_FALSE(token.Is(TokenKind::KwBreak));

        CHECK(token.IsNot(TokenKind::KwBreak));
        CHECK_FALSE(token.IsNot(TokenKind::KwReturn));
    }

    TEST_CASE("IsOneOf accepts a single token kind") {
        const Token token{TokenKind::Plus, SourceRange{}};

        CHECK(token.IsOneOf(TokenKind::Plus));
        CHECK_FALSE(token.IsOneOf(TokenKind::Minus));
    }

    TEST_CASE("IsOneOf matches any supplied token kind") {
        const Token token{TokenKind::Star, SourceRange{}};

        CHECK(token.IsOneOf(TokenKind::Star, TokenKind::Plus, TokenKind::Minus));

        CHECK(token.IsOneOf(TokenKind::Plus, TokenKind::Star, TokenKind::Minus));

        CHECK(token.IsOneOf(TokenKind::Plus, TokenKind::Minus, TokenKind::Star));

        CHECK_FALSE(token.IsOneOf(TokenKind::Plus, TokenKind::Minus, TokenKind::Slash));
    }

    TEST_CASE("Tokens preserve leading horizontal whitespace") {
        const Token token{TokenKind::Identifier, SourceRange{}, TokenFlags::LeadingSpace};

        CHECK(token.HasLeadingSpace());
        CHECK_FALSE(token.HasLeadingNewline());
        CHECK(token.GetFlags() == TokenFlags::LeadingSpace);
    }

    TEST_CASE("Tokens preserve leading newlines") {
        const Token token{TokenKind::Identifier, SourceRange{}, TokenFlags::LeadingNewline};

        CHECK_FALSE(token.HasLeadingSpace());
        CHECK(token.HasLeadingNewline());
        CHECK(token.GetFlags() == TokenFlags::LeadingNewline);
    }

    TEST_CASE("Tokens preserve combined trivia flags") {
        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        const Token token{TokenKind::Identifier, SourceRange{}, flags};

        CHECK(token.HasLeadingSpace());
        CHECK(token.HasLeadingNewline());
        CHECK(token.GetFlags() == flags);
    }

    TEST_CASE("EOF is valid at the end of a nonempty source") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "health := 100");

        REQUIRE(file.has_value());

        const SourceLocation location{*file, 13};

        const Token eof{TokenKind::EndOfFile, SourceRange{location, 0}};

        CHECK(eof.IsValid());
        CHECK(eof.IsEOF());
        CHECK(static_cast<bool>(eof));

        CHECK(eof.GetLength() == 0);
        CHECK(eof.GetRange().IsEmpty());
        CHECK(eof.GetLocation() == location);
        CHECK(eof.GetEnd() == location);
        CHECK(sources.IsValid(eof.GetRange()));

        const auto text = sources.GetText(eof.GetRange());

        REQUIRE(text.has_value());

        CHECK(text->empty());
    }

    TEST_CASE("EOF is valid in an empty source") {
        SourceManager sources;

        const auto file = sources.AddBuffer("empty.mosh", "");

        REQUIRE(file.has_value());

        const Token eof{TokenKind::EndOfFile, SourceRange{SourceLocation{*file, 0}, 0}};

        CHECK(eof.IsValid());
        CHECK(eof.IsEOF());
        CHECK(eof.GetLength() == 0);
        CHECK(eof.GetLocation() == eof.GetEnd());
        CHECK(sources.IsValid(eof.GetRange()));
    }

    TEST_CASE("EOF preserves trailing trivia information") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "value\n");

        REQUIRE(file.has_value());

        const Token eof{TokenKind::EndOfFile, SourceRange{SourceLocation{*file, 6}, 0},
            TokenFlags::LeadingNewline};

        CHECK(eof.IsValid());
        CHECK(eof.IsEOF());
        CHECK(eof.HasLeadingNewline());
        CHECK_FALSE(eof.HasLeadingSpace());
    }

    TEST_CASE("Invalid tokens preserve diagnostic source ranges") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "value := 0b102");

        REQUIRE(file.has_value());

        const Token token{
            TokenKind::Invalid, SourceRange{SourceLocation{*file, 9}, 5}, TokenFlags::LeadingSpace};

        CHECK_FALSE(token.IsValid());
        CHECK_FALSE(static_cast<bool>(token));
        CHECK_FALSE(token.IsEOF());

        CHECK(token.Is(TokenKind::Invalid));
        CHECK(token.GetRange().IsValid());
        CHECK(token.GetLength() == 5);
        CHECK(token.HasLeadingSpace());

        const auto text = sources.GetText(token.GetRange());

        REQUIRE(text.has_value());

        CHECK(*text == "0b102");
    }

    TEST_CASE("A valid token kind requires a valid source range") {
        const Token token{TokenKind::Identifier, SourceRange{}};

        CHECK(token.Is(TokenKind::Identifier));
        CHECK_FALSE(token.IsValid());
        CHECK_FALSE(token.GetRange().IsValid());
        CHECK_FALSE(static_cast<bool>(token));
    }

    TEST_CASE("The token count sentinel cannot represent a valid token") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "x");

        REQUIRE(file.has_value());

        const Token token{TokenKind::Count, SourceRange{SourceLocation{*file, 0}, 1}};

        CHECK(token.GetRange().IsValid());
        CHECK_FALSE(token.IsValid());
        CHECK_FALSE(token.IsEOF());
    }

    TEST_CASE("Overflowing source ranges invalidate tokens") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "x");

        REQUIRE(file.has_value());

        constexpr auto maximum = std::numeric_limits<std::uint32_t>::max();

        const Token token{TokenKind::Identifier, SourceRange{SourceLocation{*file, maximum}, 1}};

        CHECK_FALSE(token.IsValid());
        CHECK_FALSE(token.GetRange().IsValid());
        CHECK_FALSE(token.GetEnd().IsValid());
    }

    TEST_CASE("Source manager rejects ranges outside the source buffer") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "abc");

        REQUIRE(file.has_value());

        const Token token{TokenKind::Identifier, SourceRange{SourceLocation{*file, 0}, 10}};

        CHECK(token.IsValid());
        CHECK(token.GetRange().IsValid());

        CHECK_FALSE(sources.IsValid(token.GetRange()));
        CHECK_FALSE(sources.GetText(token.GetRange()).has_value());
    }

    TEST_CASE("Equivalent tokens compare equal") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "health");

        REQUIRE(file.has_value());

        const SourceRange range{SourceLocation{*file, 0}, 6};

        const Token first{TokenKind::Identifier, range};
        const Token second{TokenKind::Identifier, range};

        CHECK(first == second);
        CHECK_FALSE(first != second);
    }

    TEST_CASE("Token equality includes the token kind") {
        const Token first{TokenKind::Identifier, SourceRange{}};
        const Token second{TokenKind::QuotedIdentifier, SourceRange{}};

        CHECK(first != second);
    }

    TEST_CASE("Token equality includes the source range") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "x x");

        REQUIRE(file.has_value());

        const Token first{TokenKind::Identifier, SourceRange{SourceLocation{*file, 0}, 1}};

        const Token second{TokenKind::Identifier, SourceRange{SourceLocation{*file, 2}, 1}};

        CHECK(first != second);
    }

    TEST_CASE("Token equality includes source file identity") {
        SourceManager sources;

        const auto firstFile = sources.AddBuffer("first.mosh", "x");
        const auto secondFile = sources.AddBuffer("second.mosh", "x");

        REQUIRE(firstFile.has_value());
        REQUIRE(secondFile.has_value());

        const Token first{TokenKind::Identifier, SourceRange{SourceLocation{*firstFile, 0}, 1}};

        const Token second{TokenKind::Identifier, SourceRange{SourceLocation{*secondFile, 0}, 1}};

        CHECK(first != second);
    }

    TEST_CASE("Token equality includes lexical flags") {
        const Token first{TokenKind::Identifier, SourceRange{}, TokenFlags::LeadingSpace};

        const Token second{TokenKind::Identifier, SourceRange{}, TokenFlags::LeadingNewline};

        CHECK(first != second);
    }

    TEST_CASE("Token copies preserve all metadata") {
        SourceManager sources;

        const auto file = sources.AddBuffer("main.mosh", "  health");

        REQUIRE(file.has_value());

        const Token original{TokenKind::Identifier, SourceRange{SourceLocation{*file, 2}, 6},
            TokenFlags::LeadingSpace};

        const Token copy = original;

        CHECK(copy == original);
        CHECK(copy.GetKind() == original.GetKind());
        CHECK(copy.GetRange() == original.GetRange());
        CHECK(copy.GetFlags() == original.GetFlags());

        Token assigned;

        assigned = original;

        CHECK(assigned == original);
    }

    TEST_CASE("Token operations support constant evaluation") {
        constexpr Token invalid{};

        static_assert(!invalid.IsValid());
        static_assert(!invalid.IsEOF());
        static_assert(invalid.Is(TokenKind::Invalid));
        static_assert(invalid.GetFlags() == TokenFlags::None);

        constexpr Token token{TokenKind::KwReturn, SourceRange{},
            TokenFlags::LeadingSpace | TokenFlags::LeadingNewline};

        static_assert(token.Is(TokenKind::KwReturn));
        static_assert(token.IsNot(TokenKind::KwBreak));

        static_assert(
            token.IsOneOf(TokenKind::KwReturn, TokenKind::KwBreak, TokenKind::KwContinue));

        static_assert(token.HasLeadingSpace());
        static_assert(token.HasLeadingNewline());
        static_assert(token.GetLength() == 0);
        static_assert(!token.IsValid());
    }
}

} // namespace Moshiro

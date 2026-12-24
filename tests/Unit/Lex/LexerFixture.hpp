#pragma once

#include <Moshiro/Basic/SourceManager.hpp>
#include <Moshiro/Diagnostics/DiagnosticEngine.hpp>
#include <Moshiro/Diagnostics/DiagnosticOptions.hpp>
#include <Moshiro/Frontend/SourceLoader.hpp>
#include <Moshiro/Lex/Lexer.hpp>
#include <Moshiro/Lex/Token.hpp>
#include <Moshiro/Lex/TokenFlags.hpp>
#include <Moshiro/Lex/TokenKind.hpp>

#include <cstdint>
#include <doctest/doctest.h>
#include <string>
#include <string_view>
#include <utility>

namespace Moshiro {

struct LexerFixture {
    SourceManager sources;
    DiagnosticEngine diagnostics;
    SourceLoader loader;

    explicit LexerFixture(DiagnosticOptions options = {})
        : diagnostics(options), loader(sources, diagnostics) {}

    [[nodiscard]]
    Lexer CreateLexer(std::string source, CommentConsumer* commentConsumer = nullptr) {
        const auto file = loader.LoadMemory("test.mosh", std::move(source));

        REQUIRE(file.has_value());
        REQUIRE_FALSE(diagnostics.HasErrors());

        return Lexer{sources, *file, diagnostics, commentConsumer};
    }

    void CheckToken(const Token& token, TokenKind kind, std::string_view spelling,
        std::uint32_t offset, TokenFlags flags = TokenFlags::None) const {
        CAPTURE(GetTokenName(kind));
        CAPTURE(offset);

        CHECK(token.GetKind() == kind);
        CHECK(token.GetFlags() == flags);
        CHECK(token.GetLocation().GetOffset() == offset);
        CHECK(token.GetLength() == spelling.size());

        REQUIRE(token.GetRange().IsValid());

        const auto text = sources.GetText(token.GetRange());

        REQUIRE(text.has_value());

        CHECK(*text == spelling);
    }

    void CheckTokenSequence(Lexer& lexer, std::initializer_list<TokenKind> expected) const {
        std::size_t index = 0;

        for (const auto kind : expected) {
            CAPTURE(index);
            CAPTURE(GetTokenName(kind));

            const Token token = lexer.NextToken();

            CAPTURE(GetTokenName(token.GetKind()));

            REQUIRE(token.GetKind() == kind);

            CHECK(token.GetRange().IsValid());
            CHECK(token.GetLocation().GetFileID() == lexer.GetFileID());

            const auto spelling = GetTokenSpelling(kind);

            if (!spelling.empty()) {
                const auto text = sources.GetText(token.GetRange());

                REQUIRE(text.has_value());
                CHECK(*text == spelling);
            }

            ++index;
        }

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());

        CHECK(eof.IsValid());
        CHECK(eof.GetLength() == 0);
        CHECK(eof.GetLocation().GetFileID() == lexer.GetFileID());

        const auto source = sources.GetText(lexer.GetFileID());

        REQUIRE(source.has_value());

        CHECK(eof.GetLocation().GetOffset() == source->size());
    }

    void CheckEOF(
        const Token& token, std::uint32_t offset, TokenFlags flags = TokenFlags::None) const {
        CheckToken(token, TokenKind::EndOfFile, "", offset, flags);

        CHECK(token.IsEOF());
        CHECK(token.IsValid());
        CHECK(token.GetRange().IsEmpty());
        CHECK(token.GetLocation() == token.GetEnd());
    }
};

} // namespace Moshiro

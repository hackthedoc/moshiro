#pragma once

#include "Moshiro/Basic/FileID.hpp"
#include "Moshiro/Basic/SourceLocation.hpp"
#include "Moshiro/Lex/Token.hpp"
#include "Moshiro/Lex/TokenFlags.hpp"
#include "Moshiro/Lex/TokenKind.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace Moshiro {

class CommentConsumer;
class DiagnosticEngine;
class SourceManager;

class Lexer {
public:
    Lexer(const SourceManager& sources, FileID file, DiagnosticEngine& diagnostics, CommentConsumer* commentConsumer = nullptr);

    ~Lexer() = default;

    Lexer(const Lexer&) = delete;
    Lexer& operator=(const Lexer&) = delete;

    Lexer(Lexer&&) = delete;
    Lexer& operator=(Lexer&&) = delete;

    [[nodiscard]]
    Token NextToken();

    [[nodiscard]]
    FileID GetFileID() const noexcept {
        return file;
    }

    [[nodiscard]]
    std::uint32_t GetOffset() const noexcept {
        return offset;
    }

private:
    static constexpr int EndOfInput = -1;

    enum class NumericBase : std::uint8_t {
        Binary = 2,
        Octal = 8,
        Decimal = 10,
        Hexadecimal = 16,
    };

    struct DigitSequence {
        bool hasDigits = false;
        SourceLocation invalidSeparator{};
    };

    [[nodiscard]]
    bool IsAtEnd() const noexcept;

    [[nodiscard]]
    int Peek(std::size_t distance = 0) const noexcept;

    void Advance();

    bool Match(char expected);

    void SkipTrivia();

    void SkipHorizontalWhitespace();

    void ConsumeLineEnding();

    void SkipLineComment();

    void SkipBlockComment();

    void ReportComment(SourceLocation opening);

    [[nodiscard]]
    SourceLocation GetCurrentLocation() const noexcept;

    [[nodiscard]]
    SourceLocation GetTokenLocation() const noexcept;

    [[nodiscard]]
    Token MakeToken(TokenKind kind) const noexcept;

    [[nodiscard]]
    Token LexIdentifier();

    [[nodiscard]]
    Token LexQuotedIdentifier();

    [[nodiscard]]
    static bool IsDigitForBase(int c, NumericBase base) noexcept;

    [[nodiscard]]
    DigitSequence ScanDigits(NumericBase base);

    [[nodiscard]]
    Token LexNumber();

    [[nodiscard]]
    Token LexPrefixedInteger(NumericBase base);

    [[nodiscard]]
    Token LexUnsupportedNumericSuffix();

    void ConsumeNumericTail();

    void ReportInvalidNumericSeparator(SourceLocation location);

    [[nodiscard]]
    Token LexUnexpectedCharacter();

private:
    DiagnosticEngine& diagnostics;
    CommentConsumer* commentConsumer = nullptr;

    std::string_view source;

    FileID file;

    std::uint32_t offset = 0;
    std::uint32_t tokenStart = 0;

    TokenFlags leadingFlags = TokenFlags::None;
    bool emittedEOF = false;
};

} // namespace Moshiro

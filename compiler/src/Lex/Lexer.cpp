#include "Moshiro/Lex/Lexer.hpp"

#include "Moshiro/Basic/Assert.hpp"
#include "Moshiro/Basic/SourceLocation.hpp"
#include "Moshiro/Basic/SourceManager.hpp"
#include "Moshiro/Basic/SourceRange.hpp"
#include "Moshiro/Basic/UTF8.hpp"
#include "Moshiro/Diagnostics/DiagnosticEngine.hpp"
#include "Moshiro/Diagnostics/DiagnosticID.hpp"
#include "Moshiro/Lex/CharInfo.hpp"
#include "Moshiro/Lex/CommentConsumer.hpp"
#include "Moshiro/Lex/KeywordLookup.hpp"
#include "Moshiro/Lex/SymbolLookup.hpp"
#include "Moshiro/Lex/Token.hpp"
#include "Moshiro/Lex/TokenFlags.hpp"
#include "Moshiro/Lex/TokenKind.hpp"

#include <string_view>

namespace Moshiro {

namespace {

[[nodiscard]]
constexpr CommentKind ClassifyComment(std::string_view text) noexcept {
    if (text.starts_with("//")) {
        if (text.starts_with("///") && !text.starts_with("////")) {
            return CommentKind::DocumentationLine;
        }

        return CommentKind::Line;
    }

    if (text.starts_with("/**") && !text.starts_with("/***") && text != "/**/") {
        return CommentKind::DocumentationBlock;
    }

    return CommentKind::Block;
}

} // namespace

Lexer::Lexer(const SourceManager& sources, FileID file, DiagnosticEngine& diagnostics,
    CommentConsumer* commentConsumer)
    : diagnostics(diagnostics), commentConsumer(commentConsumer), file(file) {
    const auto text = sources.GetText(file);

    if (!text) {
        MOSHIRO_UNREACHABLE("Cannot lex unregistered source file {}", file.GetValue());
    }

    source = *text;

    if (UTF8::HasBOM(source)) {
        offset = static_cast<std::uint32_t>(UTF8::BOM.size());
    }

    tokenStart = offset;
}

[[nodiscard]]
Token Lexer::NextToken() {
    if (emittedEOF) {
        return MakeToken(TokenKind::EndOfFile);
    }

    leadingFlags = TokenFlags::None;

    SkipTrivia();

    tokenStart = offset;

    if (IsAtEnd()) {
        emittedEOF = true;
        return MakeToken(TokenKind::EndOfFile);
    }

    const int current = Peek();

    if (CharInfo::IsIdentifierStart(current)) {
        return LexIdentifier();
    }

    if (CharInfo::IsDecimalDigit(current)) {
        return LexNumber();
    }

    if (current == '@' && Peek(1) == '"') {
        return LexQuotedIdentifier();
    }

    if (const auto match = LookupSymbol(source.substr(offset))) {
        MOSHIRO_ASSERT(match.length <= source.size() - offset,
            "Symbol length {} exceeds remaining source size {}", match.length,
            source.size() - offset);

        offset += match.length;

        return MakeToken(match.kind);
    }

    return LexUnexpectedCharacter();
}

[[nodiscard]]
bool Lexer::IsAtEnd() const noexcept {
    return offset == source.size();
}

[[nodiscard]]
int Lexer::Peek(std::size_t distance) const noexcept {
    if (distance >= source.size() - offset) {
        return EndOfInput;
    }

    return static_cast<unsigned char>(source[offset + distance]);
}

void Lexer::Advance() {
    MOSHIRO_ASSERT(offset < source.size(), "Cannot advance lexer at offset {} in source of size {}",
        offset, source.size());
    offset++;
}

bool Lexer::Match(char expected) {
    if (Peek() != static_cast<unsigned char>(expected)) {
        return false;
    }

    Advance();
    return true;
}

void Lexer::SkipTrivia() {
    while (true) {
        switch (Peek()) {
        case ' ':
        case '\t':
            SkipHorizontalWhitespace();
            break;

        case '\n':
        case '\r':
            ConsumeLineEnding();
            break;

        case '/':
            if (Peek(1) == '/') {
                SkipLineComment();
                break;
            }

            if (Peek(1) == '*') {
                SkipBlockComment();
                break;
            }

            return;

        default:
            return;
        }
    }
}

void Lexer::SkipHorizontalWhitespace() {
    MOSHIRO_ASSERT(CharInfo::IsHorizontalWhitespace(Peek()),
        "Expected horizontal whitespace at offset {}", offset);

    leadingFlags |= TokenFlags::LeadingSpace;

    do {
        Advance();
    } while (CharInfo::IsHorizontalWhitespace(Peek()));
}

void Lexer::ConsumeLineEnding() {
    MOSHIRO_ASSERT(
        CharInfo::IsLineEndingStart(Peek()), "Expected a line ending at offset {}", offset);

    if (Match('\r')) {
        MOSHIRO_ASSERT(Peek() == '\n',
            "Standalone carriage return in a validated source at offset {}", offset - 1);
    }

    Advance();

    leadingFlags |= TokenFlags::LeadingNewline;
}

void Lexer::SkipLineComment() {
    MOSHIRO_ASSERT(Peek() == '/' && Peek(1) == '/', "Expected a line comment at offset {}", offset);

    const SourceLocation opening = GetCurrentLocation();

    leadingFlags |= TokenFlags::LeadingSpace;

    Advance();
    Advance();

    while (!IsAtEnd() && !CharInfo::IsLineEndingStart(Peek())) {
        Advance();
    }

    ReportComment(opening);
}

void Lexer::SkipBlockComment() {
    MOSHIRO_ASSERT(
        Peek() == '/' && Peek(1) == '*', "Expected a block comment at offset {}", offset);

    const SourceLocation opening = GetCurrentLocation();

    leadingFlags |= TokenFlags::LeadingSpace;

    Advance();
    Advance();

    std::uint32_t depth = 1;

    while (!IsAtEnd()) {
        switch (Peek()) {
        case '/':
            Advance();

            if (Match('*')) {
                depth++;
            }

            break;

        case '*':
            Advance();

            if (Match('/')) {
                depth--;

                if (depth == 0) {
                    ReportComment(opening);
                    return;
                }
            }

            break;

        case '\n':
        case '\r':
            ConsumeLineEnding();
            break;

        default:
            Advance();
            break;
        }
    }

    auto diagnostic = diagnostics.Report(DiagnosticID::UnterminatedBlockComment, opening);

    diagnostic.Primary(SourceRange{opening, 2}, "block comment begins here");

    if (depth > 1) {
        diagnostic.Note("{} block comment delimiters remain unmatched", depth);

        diagnostic.Help("Close each remaining block comment with '/*'");
    } else {
        diagnostic.Help("Close the block comment with '/*/");
    }

    diagnostic.Emit();
}

void Lexer::ReportComment(SourceLocation opening) {
    if (!commentConsumer) {
        return;
    }

    MOSHIRO_ASSERT(opening.GetFileID() == file, "Comment belongs to a different source file");

    MOSHIRO_ASSERT(opening.GetOffset() <= offset,
        "Comment opening offset {} exceeds lexer offset {}", opening.GetOffset(), offset);

    const auto length = offset - opening.GetOffset();

    const auto text = source.substr(opening.GetOffset(), length);

    const Comment comment{SourceRange{opening, length}, ClassifyComment(text)};

    commentConsumer->Consume(comment);
}

[[nodiscard]]
SourceLocation Lexer::GetCurrentLocation() const noexcept {
    return SourceLocation{file, offset};
}

[[nodiscard]]
SourceLocation Lexer::GetTokenLocation() const noexcept {
    return SourceLocation{file, tokenStart};
}

[[nodiscard]]
Token Lexer::MakeToken(TokenKind kind) const noexcept {
    MOSHIRO_ASSERT(
        tokenStart <= offset, "Token start {} exceeds current lexer offset {}", tokenStart, offset);

    MOSHIRO_ASSERT(
        offset <= source.size(), "Lexer offset {} exceeds source size {}", offset, source.size());

    return Token{kind, SourceRange{GetTokenLocation(), offset - tokenStart}, leadingFlags};
}

[[nodiscard]]
Token Lexer::LexIdentifier() {
    MOSHIRO_ASSERT(
        CharInfo::IsIdentifierStart(Peek()), "Expected an identifier at offset {}", offset);

    Advance();

    while (CharInfo::IsIdentifierContinuation(Peek())) {
        Advance();
    }

    const auto word = source.substr(tokenStart, offset - tokenStart);

    if (word == "_") {
        return MakeToken(TokenKind::Discard);
    }

    return MakeToken(LookupKeyword(word));
}

[[nodiscard]]
Token Lexer::LexQuotedIdentifier() {
    MOSHIRO_ASSERT(
        Peek() == '@' && Peek(1) == '"', "Expected a quoted identifier at offset {}", offset);

    Advance();
    Advance();

    const std::uint32_t contentStart = offset;

    bool invalid = false;

    while (!IsAtEnd()) {
        const int current = Peek();

        if (current == '"') {
            const auto content = source.substr(contentStart, offset - contentStart);

            Advance();

            if (content.empty()) {
                const Token token = MakeToken(TokenKind::Invalid);

                diagnostics.Report(DiagnosticID::EmptyQuotedIdentifier, token.GetLocation())
                    .Primary(token.GetRange(), "empty quoted identifier")
                    .Help("Provide a nonempty identifier")
                    .Emit();

                return token;
            }
            if (content == "_") {
                const Token token = MakeToken(TokenKind::Invalid);

                diagnostics.Report(DiagnosticID::QuotedDiscardIdentifier, token.GetLocation())
                    .Primary(token.GetRange(), "reserved discard identifier")
                    .Help("Use an unquoted '_' to discard a value or choose another name")
                    .Emit();

                return token;
            }

            return MakeToken(invalid ? TokenKind::Invalid : TokenKind::QuotedIdentifier);
        }

        if (CharInfo::IsLineEndingStart(current)) {
            break;
        }

        if (current == '\\') {
            const auto escapeStart = GetCurrentLocation();

            Advance();

            if (IsAtEnd() || CharInfo::IsLineEndingStart(Peek())) {
                break;
            }

            if (Match('"') || Match('\\')) {
                continue;
            }

            const auto decoded = UTF8::Decode(source.substr(offset));

            if (!decoded) {
                MOSHIRO_UNREACHABLE(
                    "Invalid UTF-8 in validated quoted identifier at offset {}", offset);
            }

            offset += decoded->width;

            if (!invalid) {
                const SourceRange escapeRange{escapeStart, offset - escapeStart.GetOffset()};

                diagnostics.Report(DiagnosticID::InvalidEscapeSequence, escapeStart)
                    .Primary(escapeRange, "invalid escape in quoted identifier")
                    .Help(R"(Quoted identifiers only support \" and \\)")
                    .Emit();

                invalid = true;
            }

            continue;
        }

        Advance();
    }

    const Token token = MakeToken(TokenKind::Invalid);

    diagnostics.Report(DiagnosticID::UnterminatedQuotedIdentifier, token.GetLocation())
        .Primary(SourceRange{token.GetLocation(), 2}, "quoted identifier begins here")
        .Help("Close the quoted identifier with a double quotation mark")
        .Emit();

    return token;
}

[[nodiscard]]
bool Lexer::IsDigitForBase(int c, NumericBase base) noexcept {
    switch (base) {
    case NumericBase::Binary:
        return CharInfo::IsBinaryDigit(c);

    case NumericBase::Octal:
        return CharInfo::IsOctalDigit(c);

    case NumericBase::Decimal:
        return CharInfo::IsDecimalDigit(c);

    case NumericBase::Hexadecimal:
        return CharInfo::IsHexDigit(c);
    }

    MOSHIRO_UNREACHABLE("Unknown numeric base");
}

[[nodiscard]]
Lexer::DigitSequence Lexer::ScanDigits(NumericBase base) {
    DigitSequence result;
    bool previousWasDigit = false;

    while (true) {
        const int current = Peek();

        if (IsDigitForBase(current, base)) {
            result.hasDigits = true;
            previousWasDigit = true;

            Advance();
            continue;
        }

        if (current != '_') {
            break;
        }

        if (!result.invalidSeparator.IsValid()
            && (!previousWasDigit || !IsDigitForBase(Peek(1), base))) {
            result.invalidSeparator = GetCurrentLocation();
        }

        previousWasDigit = false;
        Advance();
    }

    return result;
}

[[nodiscard]]
Token Lexer::LexNumber() {
    MOSHIRO_ASSERT(CharInfo::IsDecimalDigit(Peek()),
        "Expected a decimal digit at the beginning of a numeric literal");

    if (Peek() == '0') {
        switch (Peek(1)) {
        case 'b':
            return LexPrefixedInteger(NumericBase::Binary);

        case 'o':
            return LexPrefixedInteger(NumericBase::Octal);

        case 'x':
            return LexPrefixedInteger(NumericBase::Hexadecimal);

        case 'B':
        case 'O':
        case 'X': {
            Advance();

            const SourceLocation location = GetCurrentLocation();

            ConsumeNumericTail();

            diagnostics.Report(DiagnosticID::InvalidBasePrefix, location)
                .Primary(SourceRange{location, 1}, "uppercase base prefix")
                .Help("Use lowercase '0b', '0o', or '0x'.")
                .Emit();

            return MakeToken(TokenKind::Invalid);
        }

        default:
            break;
        }
    }

    SourceLocation invalidSeparator = ScanDigits(NumericBase::Decimal).invalidSeparator;
    TokenKind kind = TokenKind::IntegerLiteral;

    if (Peek() == '.' && CharInfo::IsDecimalDigit(Peek(1))) {
        Advance();

        kind = TokenKind::FloatingPointLiteral;

        const DigitSequence fraction = ScanDigits(NumericBase::Decimal);

        if (!invalidSeparator.IsValid()) {
            invalidSeparator = fraction.invalidSeparator;
        }
    }

    if (Peek() == 'e' || Peek() == 'E') {
        const SourceLocation exponentStart = GetCurrentLocation();

        Advance();

        kind = TokenKind::FloatingPointLiteral;

        if (Peek() == '+' || Peek() == '-') {
            Advance();
        }

        const DigitSequence exponent = ScanDigits(NumericBase::Decimal);

        if (!invalidSeparator.IsValid()) {
            invalidSeparator = exponent.invalidSeparator;
        }

        if (!exponent.hasDigits && !invalidSeparator.IsValid()) {
            const std::uint32_t length = offset - exponentStart.GetOffset();

            ConsumeNumericTail();

            diagnostics.Report(DiagnosticID::MissingExponentDigits, exponentStart)
                .Primary(SourceRange{exponentStart, length}, "expected exponent digits")
                .Help("Provide at least one decimal digit after the exponent marker and optional "
                      "sign.")
                .Emit();

            return MakeToken(TokenKind::Invalid);
        }
    }

    if (invalidSeparator.IsValid()) {
        ConsumeNumericTail();

        ReportInvalidNumericSeparator(invalidSeparator);

        return MakeToken(TokenKind::Invalid);
    }

    if (CharInfo::IsIdentifierStart(Peek())) {
        return LexUnsupportedNumericSuffix();
    }

    return MakeToken(kind);
}

[[nodiscard]]
Token Lexer::LexPrefixedInteger(Lexer::NumericBase base) {
    MOSHIRO_ASSERT(Peek() == '0', "Expected a numeric base prefix");
    MOSHIRO_ASSERT(base != NumericBase::Decimal, "Decimal integers do not have a base prefix");
    MOSHIRO_ASSERT((base == NumericBase::Binary && Peek(1) == 'b')
                       || (base == NumericBase::Octal && Peek(1) == 'o')
                       || (base == NumericBase::Hexadecimal && Peek(1) == 'x'),
        "Numeric base does not match the source prefix");

    const SourceLocation opening = GetCurrentLocation();

    Advance();
    Advance();

    const DigitSequence digits = ScanDigits(base);

    if (digits.invalidSeparator.IsValid()) {
        ConsumeNumericTail();

        ReportInvalidNumericSeparator(digits.invalidSeparator);

        return MakeToken(TokenKind::Invalid);
    }

    if (digits.hasDigits && CharInfo::IsIdentifierStart(Peek())) {
        return LexUnsupportedNumericSuffix();
    }

    if (CharInfo::IsIdentifierContinuation(Peek())) {
        const SourceLocation location = GetCurrentLocation();

        ConsumeNumericTail();

        DiagnosticID id;

        switch (base) {
        case NumericBase::Binary:
            id = DiagnosticID::InvalidBinaryDigit;
            break;

        case NumericBase::Octal:
            id = DiagnosticID::InvalidOctalDigit;
            break;

        case NumericBase::Hexadecimal:
            id = DiagnosticID::InvalidHexadecimalDigit;
            break;

        case NumericBase::Decimal:
            MOSHIRO_UNREACHABLE("Unexpected decimal base");
        }

        diagnostics.Report(id, location)
            .Primary(SourceRange{location, 1}, "invalid digit for this numeric base")
            .Emit();

        return MakeToken(TokenKind::Invalid);
    }

    if (!digits.hasDigits) {
        diagnostics.Report(DiagnosticID::MissingBaseDigits, opening)
            .Primary(SourceRange{opening, 2}, "numeric base prefix")
            .Help("Provide at least one digit after the prefix.")
            .Emit();

        return MakeToken(TokenKind::Invalid);
    }

    return MakeToken(TokenKind::IntegerLiteral);
}

[[nodiscard]]
Token Lexer::LexUnsupportedNumericSuffix() {
    MOSHIRO_ASSERT(CharInfo::IsIdentifierStart(Peek()), "Expected a numeric suffix");

    const SourceLocation suffixStart = GetCurrentLocation();

    ConsumeNumericTail();

    const std::uint32_t length = offset - suffixStart.GetOffset();

    diagnostics.Report(DiagnosticID::UnsupportedNumericSuffix, suffixStart)
        .Primary(SourceRange{suffixStart, length}, "unexpected numeric suffix")
        .Help("Use an explicit type annotation or conversion to specify a numeric type.")
        .Emit();

    return MakeToken(TokenKind::Invalid);
}

void Lexer::ConsumeNumericTail() {
    while (CharInfo::IsIdentifierContinuation(Peek())) {
        Advance();
    }
}

void Lexer::ReportInvalidNumericSeparator(SourceLocation location) {
    diagnostics.Report(DiagnosticID::InvalidNumericSeparator, location)
        .Primary(SourceRange{location, 1}, "invalid digit separator")
        .Help("Place '_' between two digits.")
        .Emit();
}

[[nodiscard]]
Token Lexer::LexUnexpectedCharacter() {
    MOSHIRO_ASSERT(!IsAtEnd(), "Cannot lex an unexpected character at the end of input");

    const auto decoded = UTF8::Decode(source.substr(offset));

    if (!decoded) {
        MOSHIRO_UNREACHABLE("Invalid UTF-8 encountered in validated source at offset {}", offset);
    }

    offset += decoded->width;

    const Token token = MakeToken(TokenKind::Invalid);

    diagnostics.Report(DiagnosticID::UnexpectedCharacter, token.GetLocation())
        .Primary(token.GetRange(), "unexpected character U+{:04X}",
            static_cast<std::uint32_t>(decoded->value))
        .Emit();

    return token;
}

} // namespace Moshiro

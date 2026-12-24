#pragma once

#include <cstdint>
#include <string_view>

namespace Moshiro {

enum class TokenKind : std::uint8_t {
#define MOSHIRO_TOKEN(Name) Name,
#include "Moshiro/Lex/TokenKinds.def"

    Count
};

static_assert(sizeof(TokenKind) == 1);
static_assert(static_cast<std::uint8_t>(TokenKind::Invalid) == 0);

[[nodiscard]]
constexpr bool IsValidTokenKind(TokenKind kind) noexcept {
    return kind > TokenKind::Invalid && kind < TokenKind::Count;
}

[[nodiscard]]
constexpr bool IsIdentifier(TokenKind kind) noexcept {
    switch (kind) {
#define MOSHIRO_IDENTIFIER(Name, Spelling) case TokenKind::Name:
#include "Moshiro/Lex/TokenKinds.def"
        return true;

    default:
        return false;
    }
}

[[nodiscard]]
constexpr bool IsKeyword(TokenKind kind) noexcept {
    switch (kind) {
#define MOSHIRO_KEYWORD(Name, Spelling) case TokenKind::Kw##Name:
#include "Moshiro/Lex/TokenKinds.def"
        return true;

    default:
        return false;
    }
}

[[nodiscard]]
constexpr bool IsLiteral(TokenKind kind) noexcept {
    switch (kind) {
#define MOSHIRO_LITERAL(Name) case TokenKind::Name:
#include "Moshiro/Lex/TokenKinds.def"
        return true;

    default:
        return false;
    }
}

[[nodiscard]]
constexpr bool IsOperator(TokenKind kind) noexcept {
    switch (kind) {
#define MOSHIRO_OPERATOR(Name, Spelling) case TokenKind::Name:
#include "Moshiro/Lex/TokenKinds.def"
        return true;

    default:
        return false;
    }
}

[[nodiscard]]
constexpr bool IsPunctuation(TokenKind kind) noexcept {
    switch (kind) {
#define MOSHIRO_PUNCTUATION(Name, Spelling) case TokenKind::Name:
#include "Moshiro/Lex/TokenKinds.def"
        return true;

    default:
        return false;
    }
}

[[nodiscard]]
constexpr bool IsInterpolation(TokenKind kind) noexcept {
    switch (kind) {
#define MOSHIRO_INTERPOLATION(Name, Spelling) case TokenKind::Name:
#include "Moshiro/Lex/TokenKinds.def"
        return true;

    default:
        return false;
    }
}

[[nodiscard]]
constexpr bool IsNumericLiteral(TokenKind kind) noexcept {
    return kind == TokenKind::IntegerLiteral || kind == TokenKind::FloatingPointLiteral;
}

[[nodiscard]]
std::string_view GetTokenName(TokenKind kind) noexcept;

[[nodiscard]]
std::string_view GetTokenSpelling(TokenKind kind) noexcept;

} // namespace Moshiro

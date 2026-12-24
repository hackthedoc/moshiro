#pragma once

#include "Moshiro/Basic/SourceLocation.hpp"
#include "Moshiro/Basic/SourceRange.hpp"
#include "Moshiro/Lex/TokenFlags.hpp"
#include "Moshiro/Lex/TokenKind.hpp"

#include <concepts>
#include <cstdint>
#include <type_traits>

namespace Moshiro {

class Token {
public:
    constexpr Token() noexcept = default;

    constexpr Token(TokenKind kind, SourceRange range, TokenFlags flags = TokenFlags::None) noexcept
        : range(range), kind(kind), flags(flags) {}

    [[nodiscard]]
    constexpr TokenKind GetKind() const noexcept {
        return kind;
    }

    [[nodiscard]]
    constexpr TokenFlags GetFlags() const noexcept {
        return flags;
    }

    [[nodiscard]]
    constexpr SourceRange GetRange() const noexcept {
        return range;
    }

    [[nodiscard]]
    constexpr SourceLocation GetLocation() const noexcept {
        return range.GetBegin();
    }

    [[nodiscard]]
    constexpr SourceLocation GetEnd() const noexcept {
        return range.GetEnd();
    }

    [[nodiscard]]
    constexpr std::uint32_t GetLength() const noexcept {
        return range.GetLength();
    }

    [[nodiscard]]
    constexpr bool Is(TokenKind expected) const noexcept {
        return kind == expected;
    }

    [[nodiscard]]
    constexpr bool IsNot(TokenKind expected) const noexcept {
        return kind != expected;
    }

    template <typename... Kinds> requires(std::same_as<Kinds, TokenKind> && ...)
    [[nodiscard]]
    constexpr bool IsOneOf(TokenKind first, Kinds... rest) const noexcept {
        return Is(first) || (Is(rest) || ...);
    }

    [[nodiscard]]
    constexpr bool IsValid() const noexcept {
        return IsValidTokenKind(kind) && range.IsValid();
    }

    [[nodiscard]]
    constexpr bool IsEOF() const noexcept {
        return kind == TokenKind::EndOfFile;
    }

    [[nodiscard]]
    constexpr bool HasLeadingSpace() const noexcept {
        return HasAnyFlag(flags, TokenFlags::LeadingSpace);
    }

    [[nodiscard]]
    constexpr bool HasLeadingNewline() const noexcept {
        return HasAnyFlag(flags, TokenFlags::LeadingNewline);
    }

    [[nodiscard]]
    constexpr explicit operator bool() const noexcept {
        return IsValid();
    }

    constexpr bool operator==(const Token&) const noexcept = default;

private:
    SourceRange range;
    TokenKind kind = TokenKind::Invalid;
    TokenFlags flags = TokenFlags::None;
};

static_assert(sizeof(Token) == 16);
static_assert(std::is_trivially_copyable_v<Token>);
static_assert(std::is_standard_layout_v<Token>);

} // namespace Moshiro

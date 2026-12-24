#pragma once

#include <cstdint>
#include <utility>

namespace Moshiro {

enum class TokenFlags : std::uint8_t {
    None = 0,
    LeadingSpace = 1u << 0u,
    LeadingNewline = 1u << 1u,
};

[[nodiscard]]
constexpr TokenFlags operator|(TokenFlags lhs, TokenFlags rhs) noexcept {
    return static_cast<TokenFlags>(std::to_underlying(lhs) | std::to_underlying(rhs));
}

[[nodiscard]]
constexpr TokenFlags operator&(TokenFlags lhs, TokenFlags rhs) noexcept {
    return static_cast<TokenFlags>(std::to_underlying(lhs) & std::to_underlying(rhs));
}

constexpr TokenFlags& operator|=(TokenFlags& lhs, TokenFlags rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

constexpr TokenFlags& operator&=(TokenFlags& lhs, TokenFlags rhs) noexcept {
    lhs = lhs & rhs;
    return lhs;
}

[[nodiscard]]
constexpr bool HasAnyFlag(TokenFlags flags, TokenFlags mask) noexcept {
    return (flags & mask) != TokenFlags::None;
}

[[nodiscard]]
constexpr bool HasAllFlags(TokenFlags flags, TokenFlags mask) noexcept {
    return (flags & mask) == mask;
}

static_assert(sizeof(TokenFlags) == 1);

} // namespace Moshiro

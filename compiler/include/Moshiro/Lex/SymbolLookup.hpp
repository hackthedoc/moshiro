#pragma once

#include "Moshiro/Lex/TokenKind.hpp"

#include <cstdint>
#include <string_view>
#include <type_traits>


namespace Moshiro {

struct SymbolMatch {
    TokenKind kind = TokenKind::Invalid;
    std::uint8_t length = 0;

    [[nodiscard]]
    constexpr bool IsValid() const noexcept {
        return kind != TokenKind::Invalid && length != 0;
    }

    [[nodiscard]]
    constexpr explicit operator bool() const noexcept {
        return IsValid();
    }

    constexpr bool operator==(const SymbolMatch&) const noexcept = default;
};

static_assert(sizeof(SymbolMatch) == 2);
static_assert(std::is_trivially_copyable_v<SymbolMatch>);
static_assert(std::is_standard_layout_v<SymbolMatch>);

[[nodiscard]]
SymbolMatch LookupSymbol(std::string_view source) noexcept;

} // namespace Moshiro

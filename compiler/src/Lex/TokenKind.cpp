#include "Moshiro/Lex/TokenKind.hpp"

#include "Moshiro/Basic/Assert.hpp"

#include <array>
#include <cstddef>
#include <string_view>

namespace Moshiro {

namespace {

struct TokenInfo {
    std::string_view name;
    std::string_view spelling;
};

constexpr auto TokenInfos = std::array{
#define MOSHIRO_TOKEN(Name) TokenInfo{#Name, ""},
#define MOSHIRO_IDENTIFIER(Name, Spelling) TokenInfo{#Name, Spelling},
#define MOSHIRO_INTERPOLATION(Name, Spelling) TokenInfo{#Name, Spelling},
#define MOSHIRO_KEYWORD(Name, Spelling) TokenInfo{"Kw" #Name, Spelling},
#define MOSHIRO_OPERATOR(Name, Spelling) TokenInfo{#Name, Spelling},
#define MOSHIRO_PUNCTUATION(Name, Spelling) TokenInfo{#Name, Spelling},
#include "Moshiro/Lex/TokenKinds.def"
};

static_assert(TokenInfos.size() == static_cast<std::size_t>(TokenKind::Count));

[[nodiscard]]
const TokenInfo& GetTokenInfo(TokenKind kind) noexcept {
    const auto index = static_cast<std::size_t>(kind);

    if (index >= TokenInfos.size()) {
        MOSHIRO_UNREACHABLE("Unknown token kind {}", index);
    }

    return TokenInfos[index];
}

} // namespace

[[nodiscard]]
std::string_view GetTokenName(TokenKind kind) noexcept {
    return GetTokenInfo(kind).name;
}

[[nodiscard]]
std::string_view GetTokenSpelling(TokenKind kind) noexcept {
    return GetTokenInfo(kind).spelling;
}

} // namespace Moshiro

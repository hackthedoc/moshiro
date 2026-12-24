#include "Moshiro/Lex/KeywordLookup.hpp"

#include "Moshiro/Lex/TokenKind.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>


namespace Moshiro {

namespace {

struct KeywordEntry {
    std::string_view spelling;
    TokenKind kind;
};

constexpr auto Keywords = std::array{
#define MOSHIRO_KEYWORD(Name, Spelling) \
    KeywordEntry{Spelling, TokenKind::Kw##Name},
#include "Moshiro/Lex/TokenKinds.def"
};

consteval bool ValidateKeywords() {
    for (std::size_t i = 0; i < Keywords.size(); i++) {
        const auto& keyword = Keywords[i];

        if (keyword.spelling.empty()) {
            return false;
        }

        for (const char c : keyword.spelling) {
            if (c < 'a' || c > 'z') {
                return false;
            }
        }

        for (std::size_t j = i + 1; j < Keywords.size(); j++) {
            if (keyword.spelling == Keywords[j].spelling) {
                return false;
            }
        }
    }

    return true;
}

static_assert(!Keywords.empty());
static_assert(ValidateKeywords(), "Invalid or duplicate keyword spelling");

constexpr auto KeywordLength = [](const KeywordEntry& entry) {
    return entry.spelling.size();
};

constexpr std::size_t MinKeywordLength = std::ranges::min(Keywords, {}, KeywordLength).spelling.size();

constexpr std::size_t MaxKeywordLength = std::ranges::max(Keywords, {}, KeywordLength).spelling.size();

struct KeywordTable {
    std::array<KeywordEntry, Keywords.size()> entries;
    std::array<std::size_t, MaxKeywordLength + 2> offsets{};
};

consteval KeywordTable BuildKeywordTable() {
    KeywordTable table{};

    table.entries = Keywords;

    std::ranges::sort(table.entries, {}, KeywordLength);

    std::size_t index = 0;

    for (std::size_t length = 0; length < table.offsets.size(); length++) {
        while (index < table.entries.size() && table.entries[index].spelling.size() < length) {
            index++;
        }

        table.offsets[length] = index;
    }

    return table;
}

constexpr auto LookupTable = BuildKeywordTable();

[[nodiscard]]
constexpr TokenKind FindKeyword(std::string_view word) noexcept {
    const auto length = word.size();

    if (length < MinKeywordLength || length > MaxKeywordLength) {
        return TokenKind::Identifier;
    }

    const auto begin = LookupTable.offsets[length];
    const auto end = LookupTable.offsets[length + 1];

    for (std::size_t i = begin; i < end; i++) {
        const auto& entry = LookupTable.entries[i];

        if (entry.spelling == word) {
            return entry.kind;
        }
    }

    return TokenKind::Identifier;
}

consteval bool VerifyKeywordLookup() {
    for (const auto& keyword : Keywords) {
        if (FindKeyword(keyword.spelling) != keyword.kind) {
            return false;
        }
    }

    return true;
}

static_assert(VerifyKeywordLookup());

static_assert(FindKeyword("") == TokenKind::Identifier);
static_assert(FindKeyword("returnValue") == TokenKind::Identifier);
static_assert(FindKeyword("Return") == TokenKind::Identifier);
static_assert(FindKeyword("return") == TokenKind::KwReturn);

} // namespace

[[nodiscard]]
TokenKind LookupKeyword(std::string_view word) noexcept {
    return FindKeyword(word);
}

} // namespace Moshiro

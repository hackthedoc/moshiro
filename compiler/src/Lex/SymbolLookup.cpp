#include "Moshiro/Lex/SymbolLookup.hpp"

#include "Moshiro/Lex/CharInfo.hpp"
#include "Moshiro/Lex/TokenKind.hpp"

#include <array>
#include <cstddef>
#include <string_view>

namespace Moshiro {

namespace {

struct SymbolEntry {
    std::string_view spelling;
    TokenKind kind;
};

constexpr auto Symbols = std::array{
#define MOSHIRO_OPERATOR(Name, Spelling) SymbolEntry{Spelling, TokenKind::Name},

#define MOSHIRO_PUNCTUATION(Name, Spelling) SymbolEntry{Spelling, TokenKind::Name},

#include "Moshiro/Lex/TokenKinds.def"
};

consteval bool ValidateSymbols() {
    for (std::size_t i = 0; i < Symbols.size(); ++i) {
        const auto& symbol = Symbols[i];

        if (symbol.spelling.empty()) {
            return false;
        }

        if (symbol.spelling.size() > std::numeric_limits<std::uint8_t>::max()) {
            return false;
        }

        for (std::size_t j = i + 1; j < Symbols.size(); ++j) {
            if (symbol.spelling == Symbols[j].spelling) {
                return false;
            }
        }

        for (const char c : symbol.spelling) {
            const auto byte = static_cast<unsigned char>(c);

            if (!CharInfo::IsASCII(byte)) {
                return false;
            }

            if (CharInfo::IsIdentifierContinuation(byte)) {
                return false;
            }

            if (byte < 0x21 || byte > 0x7E) {
                return false;
            }
        }
    }

    return true;
}

static_assert(ValidateSymbols(), "Invalid or duplicate symbolic token definition");

consteval std::size_t CountSymbolNodes() {
    std::size_t count = 1;

    for (std::size_t i = 0; i < Symbols.size(); ++i) {
        const auto& symbol = Symbols[i];

        for (std::size_t length = 1; length <= symbol.spelling.size(); ++length) {
            const auto prefix = symbol.spelling.substr(0, length);

            bool exists = false;

            for (std::size_t j = 0; j < i; ++j) {
                const auto& previous = Symbols[j];

                if (previous.spelling.starts_with(prefix)) {
                    exists = true;
                    break;
                }
            }

            if (!exists) {
                ++count;
            }
        }
    }

    return count;
}

constexpr std::size_t SymbolNodeCount = CountSymbolNodes();

using SymbolIndex = std::uint8_t;

constexpr SymbolIndex NoSymbol = 0;

static_assert(SymbolNodeCount - 1 <= std::numeric_limits<SymbolIndex>::max(),
    "Symbol trie exceeds the available node index range");

struct SymbolNode {
    TokenKind kind = TokenKind::Invalid;

    std::uint8_t character = 0;

    SymbolIndex firstChild = NoSymbol;
    SymbolIndex nextSibling = NoSymbol;
};

static_assert(sizeof(SymbolNode) == 4);

struct SymbolTable {
    std::array<SymbolIndex, 128> roots{};
    std::array<SymbolNode, SymbolNodeCount> nodes{};
};

[[nodiscard]]
constexpr SymbolIndex FindChild(
    const SymbolTable& table, SymbolIndex parent, std::uint8_t character) noexcept {
    auto index = table.nodes[parent].firstChild;

    while (index != NoSymbol) {
        const auto& node = table.nodes[index];

        if (node.character == character) {
            return index;
        }

        index = node.nextSibling;
    }

    return NoSymbol;
}

consteval SymbolTable BuildSymbolTable() {
    SymbolTable table{};

    std::size_t nextIndex = 1;

    for (const auto& symbol : Symbols) {
        SymbolIndex current = NoSymbol;

        for (const char c : symbol.spelling) {
            const auto character = static_cast<std::uint8_t>(c);

            if (current == NoSymbol) {
                auto& root = table.roots[character];

                if (root == NoSymbol) {
                    root = static_cast<SymbolIndex>(nextIndex++);

                    table.nodes[root].character = character;
                }

                current = root;

                continue;
            }

            auto child = FindChild(table, current, character);

            if (child == NoSymbol) {
                child = static_cast<SymbolIndex>(nextIndex++);

                auto& node = table.nodes[child];

                node.character = character;
                node.nextSibling = table.nodes[current].firstChild;

                table.nodes[current].firstChild = child;
            }

            current = child;
        }

        table.nodes[current].kind = symbol.kind;
    }

    return table;
}

constexpr auto LookupTable = BuildSymbolTable();

[[nodiscard]]
constexpr SymbolMatch FindSymbol(std::string_view source) noexcept {
    if (source.empty()) {
        return {};
    }

    const auto first = static_cast<unsigned char>(source.front());

    if (!CharInfo::IsASCII(first)) {
        return {};
    }

    auto index = LookupTable.roots[first];

    if (index == NoSymbol) {
        return {};
    }

    SymbolMatch match{};

    std::size_t length = 1;

    while (true) {
        const auto& node = LookupTable.nodes[index];

        if (node.kind != TokenKind::Invalid) {
            match = SymbolMatch{node.kind, static_cast<std::uint8_t>(length)};
        }

        if (node.firstChild == NoSymbol || length == source.size()) {
            break;
        }

        const auto character = static_cast<unsigned char>(source[length]);

        const auto child = FindChild(LookupTable, index, character);

        if (child == NoSymbol) {
            break;
        }

        index = child;
        length++;
    }

    return match;
}

consteval bool VerifySymbolLookup() {
    for (const auto& symbol : Symbols) {
        const auto match = FindSymbol(symbol.spelling);

        if (match.kind != symbol.kind) {
            return false;
        }

        if (match.length != symbol.spelling.size()) {
            return false;
        }
    }

    return true;
}

static_assert(VerifySymbolLookup(), "Generated symbol trie failed verification");

static_assert(FindSymbol("") == SymbolMatch{});
static_assert(FindSymbol("?") == SymbolMatch{});
static_assert(FindSymbol("xor=") == SymbolMatch{});

static_assert(FindSymbol("+++") == SymbolMatch{TokenKind::PlusPlus, 2});

static_assert(FindSymbol("<=>") == SymbolMatch{TokenKind::Spaceship, 3});

static_assert(FindSymbol("<<=value") == SymbolMatch{TokenKind::LessLessEqual, 3});

static_assert(FindSymbol("..=10") == SymbolMatch{TokenKind::DotDotEqual, 3});

static_assert(FindSymbol("?\?=value") == SymbolMatch{TokenKind::QuestionQuestionEqual, 3});

} // namespace

[[nodiscard]]
SymbolMatch LookupSymbol(std::string_view source) noexcept {
    return FindSymbol(source);
}

} // namespace Moshiro

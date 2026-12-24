#include "Moshiro/Lex/TokenFlags.hpp"

#include <cstdint>
#include <doctest/doctest.h>
#include <type_traits>
#include <utility>

namespace Moshiro {

TEST_SUITE("Lex.TokenFlags") {
    TEST_CASE("Token flags retain their compact representation") {
        static_assert(sizeof(TokenFlags) == 1);

        static_assert(std::is_same_v<std::underlying_type_t<TokenFlags>, std::uint8_t>);

        CHECK(std::to_underlying(TokenFlags::None) == 0);
        CHECK(std::to_underlying(TokenFlags::LeadingSpace) == 1);
        CHECK(std::to_underlying(TokenFlags::LeadingNewline) == 2);
    }

    TEST_CASE("Default initialization produces no flags") {
        const TokenFlags flags{};

        CHECK(flags == TokenFlags::None);

        CHECK_FALSE(HasAnyFlag(flags, TokenFlags::LeadingSpace));
        CHECK_FALSE(HasAnyFlag(flags, TokenFlags::LeadingNewline));
    }

    TEST_CASE("Individual flags occupy independent bits") {
        const auto intersection = TokenFlags::LeadingSpace & TokenFlags::LeadingNewline;

        CHECK(intersection == TokenFlags::None);
    }

    TEST_CASE("Bitwise OR combines flags") {
        const auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CHECK(std::to_underlying(flags) == 3);

        CHECK(HasAnyFlag(flags, TokenFlags::LeadingSpace));
        CHECK(HasAnyFlag(flags, TokenFlags::LeadingNewline));
    }

    TEST_CASE("Bitwise AND retains matching flags") {
        const auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CHECK((flags & TokenFlags::LeadingSpace) == TokenFlags::LeadingSpace);
        CHECK((flags & TokenFlags::LeadingNewline) == TokenFlags::LeadingNewline);
        CHECK((flags & TokenFlags::None) == TokenFlags::None);
    }

    TEST_CASE("Compound OR accumulates flags") {
        auto flags = TokenFlags::None;

        flags |= TokenFlags::LeadingSpace;

        CHECK(HasAnyFlag(flags, TokenFlags::LeadingSpace));
        CHECK_FALSE(HasAnyFlag(flags, TokenFlags::LeadingNewline));

        flags |= TokenFlags::LeadingNewline;

        CHECK(HasAnyFlag(flags, TokenFlags::LeadingSpace));
        CHECK(HasAnyFlag(flags, TokenFlags::LeadingNewline));
    }

    TEST_CASE("Compound AND retains selected flags") {
        auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        flags &= TokenFlags::LeadingNewline;

        CHECK_FALSE(HasAnyFlag(flags, TokenFlags::LeadingSpace));
        CHECK(HasAnyFlag(flags, TokenFlags::LeadingNewline));

        flags &= TokenFlags::None;

        CHECK(flags == TokenFlags::None);
    }

    TEST_CASE("Adding an existing flag is idempotent") {
        auto flags = TokenFlags::LeadingSpace;

        flags |= TokenFlags::LeadingSpace;
        flags |= TokenFlags::LeadingSpace;

        CHECK(flags == TokenFlags::LeadingSpace);
    }

    TEST_CASE("HasAnyFlag accepts partial matches") {
        const auto mask = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CHECK(HasAnyFlag(TokenFlags::LeadingSpace, mask));
        CHECK(HasAnyFlag(TokenFlags::LeadingNewline, mask));
        CHECK(HasAnyFlag(mask, mask));

        CHECK_FALSE(HasAnyFlag(TokenFlags::None, mask));
    }

    TEST_CASE("HasAllFlags requires complete matches") {
        const auto mask = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CHECK(HasAllFlags(mask, mask));
        CHECK(HasAllFlags(mask, TokenFlags::LeadingSpace));
        CHECK(HasAllFlags(mask, TokenFlags::LeadingNewline));

        CHECK_FALSE(HasAllFlags(TokenFlags::LeadingSpace, mask));
        CHECK_FALSE(HasAllFlags(TokenFlags::LeadingNewline, mask));
        CHECK_FALSE(HasAllFlags(TokenFlags::None, mask));
    }

    TEST_CASE("Empty masks follow set containment semantics") {
        const auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CHECK_FALSE(HasAnyFlag(flags, TokenFlags::None));
        CHECK_FALSE(HasAnyFlag(TokenFlags::None, TokenFlags::None));

        CHECK(HasAllFlags(flags, TokenFlags::None));
        CHECK(HasAllFlags(TokenFlags::None, TokenFlags::None));
    }

    TEST_CASE("Compound operators return the modified object") {
        auto flags = TokenFlags::None;

        CHECK(&(flags |= TokenFlags::LeadingSpace) == &flags);
        CHECK(&(flags &= TokenFlags::LeadingSpace) == &flags);
    }

    TEST_CASE("Flag operations support constant evaluation") {
        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        static_assert(HasAnyFlag(flags, TokenFlags::LeadingSpace));
        static_assert(HasAnyFlag(flags, TokenFlags::LeadingNewline));
        static_assert(HasAllFlags(flags, flags));

        static_assert((flags & TokenFlags::LeadingSpace) == TokenFlags::LeadingSpace);

        static_assert((flags | TokenFlags::None) == flags);

        static_assert([] {
            auto value = TokenFlags::None;

            value |= TokenFlags::LeadingSpace;
            value |= TokenFlags::LeadingNewline;
            value &= TokenFlags::LeadingSpace;

            return value == TokenFlags::LeadingSpace;
        }());
    }
}

} // namespace Moshiro

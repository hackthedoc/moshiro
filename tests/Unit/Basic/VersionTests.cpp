#include <moshiro/Basic/Version.hpp>

#include <doctest/doctest.h>

#include <string_view>
#include <type_traits>

namespace Moshiro {

TEST_SUITE("Basic.Version") {
    TEST_CASE("Compiler version is not empty") {
        CHECK_FALSE(GetVersion().empty());
    }

    TEST_CASE("Compiler version is consistent across calls") {
        const auto first = GetVersion();
        const auto second = GetVersion();

        CHECK(first == second);
    }

    TEST_CASE("Compiler version does not contain whitespace") {
        const auto version = GetVersion();

        CHECK(version.find_first_of(" \t\r\n") == std::string_view::npos);
    }
}

static_assert(std::is_same_v<decltype(GetVersion()), std::string_view>);
static_assert(noexcept(GetVersion()));

} // namespace Moshiro

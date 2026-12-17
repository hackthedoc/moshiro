#include <Moshiro/Basic/SourceLocation.hpp>

#include <doctest/doctest.h>

#include <cstdint>
#include <limits>
#include <type_traits>

namespace Moshiro {

TEST_SUITE("Basic.SourceLocation") {
    TEST_CASE("Default constructed location is invalid") {
        SourceLocation location;

        CHECK_FALSE(location.IsValid());
        CHECK_FALSE(static_cast<bool>(location));
        CHECK_FALSE(location.GetFileID().IsValid());
        CHECK(location.GetOffset() == 0);
    }

    TEST_CASE("Construction preserves the supplied offset") {
        SourceLocation location{FileID{}, 42};

        CHECK(location.GetOffset() == 42);
    }

    TEST_CASE("A nonzero offset does not make an invalid location valid") {
        SourceLocation location{FileID{}, 42};

        CHECK_FALSE(location.IsValid());
    }

    TEST_CASE("Locations with identical components compare equal") {
        SourceLocation first{FileID{}, 42};
        SourceLocation second{FileID{}, 42};

        CHECK(first == second);
    }

    TEST_CASE("Locations with different offsets compare unequal") {
        SourceLocation first{FileID{}, 42};
        SourceLocation second{FileID{}, 84};

        CHECK(first != second);
    }

    TEST_CASE("Maximum offset is preserved") {
        constexpr auto MaxOffset = std::numeric_limits<std::uint32_t>::max();

        SourceLocation location{FileID{}, MaxOffset};

        CHECK(location.GetOffset() == MaxOffset);
    }

    TEST_CASE("Copying preserves location components") {
        SourceLocation original{FileID{}, 128};
        SourceLocation copy = original;

        CHECK(copy == original);
        CHECK(copy.GetOffset() == 128);
        CHECK(copy.GetFileID() == original.GetFileID());
    }
}

static_assert(!SourceLocation{}.IsValid());
static_assert(SourceLocation{}.GetOffset() == 0);

static_assert(std::is_trivially_copyable_v<SourceLocation>);
static_assert(std::is_nothrow_default_constructible_v<SourceLocation>);
static_assert(std::is_nothrow_constructible_v<SourceLocation, FileID, std::uint32_t>);

} // namespace Moshiro

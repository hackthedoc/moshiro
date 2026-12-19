#include <Moshiro/Basic/SourceRange.hpp>
#include <Moshiro/Basic/SourceManager.hpp>

#include <doctest/doctest.h>

#include <cstdint>
#include <limits>
#include <type_traits>

namespace Moshiro {

TEST_SUITE("Basic.SourceRange") {
    TEST_CASE("Source ranges use half-open interval semantics") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "0123456789");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 2}, 5};

        REQUIRE(range.IsValid());

        SUBCASE("Beginning is included") {
            CHECK(range.Contains(SourceLocation{*file, 2}));
        }

        SUBCASE("Interior locations are included") {
            CHECK(range.Contains(SourceLocation{*file, 4}));
        }

        SUBCASE("Last byte is included") {
            CHECK(range.Contains(SourceLocation{*file, 6}));
        }

        SUBCASE("Endpoint is excluded") {
            CHECK_FALSE(range.Contains(SourceLocation{*file, 7}));
        }

        SUBCASE("Preceding locations are excluded") {
            CHECK_FALSE(range.Contains(SourceLocation{*file, 1}));
        }

        SUBCASE("Following locations are excluded") {
            CHECK_FALSE(range.Contains(SourceLocation{*file, 8}));
        }
    }

    TEST_CASE("Source range containment") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "0123456789");

        REQUIRE(file.has_value());

        SourceRange outer{SourceLocation{*file, 2}, 6};

        SUBCASE("Range contains itself") {
            CHECK(outer.Contains(outer));
        }

        SUBCASE("Fully enclosed range is contained") {
            SourceRange inner{SourceLocation{*file, 3}, 2};

            CHECK(outer.Contains(inner));
            CHECK_FALSE(inner.Contains(outer));
        }

        SUBCASE("Partially overlapping range is not contained") {
            SourceRange other{SourceLocation{*file, 6}, 4};

            CHECK_FALSE(outer.Contains(other));
        }

        SUBCASE("Empty range at beginning is contained") {
            SourceRange empty{SourceLocation{*file, 2}, 0};

            CHECK(outer.Contains(empty));
        }

        SUBCASE("Empty range at endpoint is contained") {
            SourceRange empty{SourceLocation{*file, 8}, 0};

            CHECK(outer.Contains(empty));
        }

        SUBCASE("Empty range outside bounds is excluded") {
            SourceRange empty{SourceLocation{*file, 9}, 0};

            CHECK_FALSE(outer.Contains(empty));
        }
    }

    TEST_CASE("Source range overlap detection") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "0123456789");

        REQUIRE(file.has_value());

        SourceRange first{SourceLocation{*file, 2}, 4};

        SUBCASE("Nonempty range overlaps itself") {
            CHECK(first.Overlaps(first));
        }

        SUBCASE("Partially overlapping ranges intersect") {
            SourceRange second{SourceLocation{*file, 4}, 4};

            CHECK(first.Overlaps(second));
            CHECK(second.Overlaps(first));
        }

        SUBCASE("Fully enclosed ranges intersect") {
            SourceRange second{SourceLocation{*file, 3}, 2};

            CHECK(first.Overlaps(second));
            CHECK(second.Overlaps(first));
        }

        SUBCASE("Adjacent ranges do not overlap") {
            SourceRange second{SourceLocation{*file, 6}, 3};

            CHECK_FALSE(first.Overlaps(second));
            CHECK_FALSE(second.Overlaps(first));
        }

        SUBCASE("Disjoint ranges do not overlap") {
            SourceRange second{SourceLocation{*file, 8}, 2};

            CHECK_FALSE(first.Overlaps(second));
            CHECK_FALSE(second.Overlaps(first));
        }

        SUBCASE("Empty ranges never overlap") {
            SourceRange empty{SourceLocation{*file, 4}, 0};

            CHECK_FALSE(first.Overlaps(empty));
            CHECK_FALSE(empty.Overlaps(first));
            CHECK_FALSE(empty.Overlaps(empty));
        }
    }

    TEST_CASE("Source ranges from different files remain independent") {
        SourceManager sources;

        auto first = sources.AddBuffer("first.mosh", "Hello");
        auto second = sources.AddBuffer("second.mosh", "Hello");

        REQUIRE(first.has_value());
        REQUIRE(second.has_value());

        SourceRange firstRange{SourceLocation{*first, 0}, 5};
        SourceRange secondRange{SourceLocation{*second, 0}, 5};

        CHECK(firstRange != secondRange);

        CHECK_FALSE(firstRange.Contains(secondRange));
        CHECK_FALSE(secondRange.Contains(firstRange));

        CHECK_FALSE(firstRange.Contains(secondRange.GetBegin()));
        CHECK_FALSE(secondRange.Contains(firstRange.GetBegin()));

        CHECK_FALSE(firstRange.Overlaps(secondRange));
        CHECK_FALSE(secondRange.Overlaps(firstRange));
    }

    TEST_CASE("Source range endpoint overflow protection") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "");

        REQUIRE(file.has_value());

        constexpr auto MaxOffset =
            std::numeric_limits<std::uint32_t>::max();

        SUBCASE("Maximum representable endpoint is valid") {
            SourceRange range{SourceLocation{*file, MaxOffset - 10}, 10};

            CHECK(range.IsValid());
            CHECK(range.GetEnd().GetOffset() == MaxOffset);
        }

        SUBCASE("Overflowing endpoint invalidates the range") {
            SourceRange range{SourceLocation{*file, MaxOffset - 10}, 11};

            CHECK_FALSE(range.IsValid());
            CHECK_FALSE(range.GetEnd().IsValid());
        }

        SUBCASE("Empty range at maximum offset is representable") {
            SourceRange range{SourceLocation{*file, MaxOffset}, 0};

            CHECK(range.IsValid());
            CHECK(range.IsEmpty());
            CHECK(range.GetBegin() == range.GetEnd());
        }
    }

}

static_assert(SourceRange{}.IsEmpty());
static_assert(!SourceRange{}.IsValid());
static_assert(SourceRange{}.GetLength() == 0);

static_assert(std::is_nothrow_default_constructible_v<SourceRange>);
static_assert(std::is_nothrow_constructible_v<SourceRange, SourceLocation, std::uint32_t>);

} // namespace Moshiro


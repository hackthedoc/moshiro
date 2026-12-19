#include <Moshiro/Basic/FileID.hpp>
#include <Moshiro/Basic/SourceManager.hpp>

#include <doctest/doctest.h>

#include <cstdint>
#include <type_traits>

namespace Moshiro {

TEST_SUITE("Basic.FileID") {
    TEST_CASE("Default constructed identifier is invalid") {
        FileID file;

        CHECK_FALSE(file.IsValid());
        CHECK_FALSE(static_cast<bool>(file));
        CHECK(file.GetValue() == 0);
    }

    TEST_CASE("Default constructed identifiers compare equal") {
        FileID first;
        FileID second;

        CHECK(first == second);
        CHECK_FALSE(first != second);
    }

    TEST_CASE("Copying preserves identifier value") {
        FileID original;
        FileID copy = original;

        CHECK(copy == original);
        CHECK(copy.GetValue() == original.GetValue());
    }

    TEST_CASE("Registered files produce valid identifiers") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "");

        REQUIRE(file.has_value());

        CHECK(file->IsValid());
        CHECK(static_cast<bool>(*file));
        CHECK(file->GetValue() != 0);
    }

    TEST_CASE("Copying a valid identifier preserves its identity") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "");

        REQUIRE(file.has_value());

        FileID copy = *file;

        CHECK(copy.IsValid());
        CHECK(copy == *file);
        CHECK(copy.GetValue() == file->GetValue());
    }

    TEST_CASE("Valid and invalid identifiers compare unequal") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "");

        REQUIRE(file.has_value());

        CHECK(*file != FileID{});
    }
}

static_assert(!FileID{}.IsValid());
static_assert(FileID{} == FileID{});

static_assert(std::is_nothrow_default_constructible_v<FileID>);
static_assert(std::is_trivially_copyable_v<FileID>);

static_assert(!std::is_constructible_v<FileID, std::uint32_t>);
static_assert(!std::is_convertible_v<FileID, std::uint32_t>);

} // namespace Moshiro

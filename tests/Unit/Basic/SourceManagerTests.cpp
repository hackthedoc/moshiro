#include <Moshiro/Basic/SourceManager.hpp>

#include <cstdint>
#include <doctest/doctest.h>
#include <limits>
#include <type_traits>


namespace Moshiro {

TEST_SUITE("Basic.SourceManager") {
    TEST_CASE("New source manager is empty") {
        SourceManager sources;

        CHECK(sources.GetFileCount() == 0);
    }

    TEST_CASE("Registering a source produces a valid identifier") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "health := 100");

        REQUIRE(file.has_value());

        CHECK(file->IsValid());
        CHECK(sources.IsValid(*file));
        CHECK(sources.GetFileCount() == 1);
    }

    TEST_CASE("Different sources receive distinct identifiers") {
        SourceManager sources;

        auto first = sources.AddBuffer("first.mosh", "First");
        auto second = sources.AddBuffer("second.mosh", "Second");

        REQUIRE(first.has_value());
        REQUIRE(second.has_value());

        CHECK(*first != *second);
        CHECK(sources.GetFileCount() == 2);
    }

    TEST_CASE("Source name is preserved") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "");

        REQUIRE(file.has_value());

        auto name = sources.GetName(*file);

        REQUIRE(name.has_value());
        CHECK(*name == "main.mosh");
    }

    TEST_CASE("Source text is preserved") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "health := 100");

        REQUIRE(file.has_value());

        auto text = sources.GetText(*file);

        REQUIRE(text.has_value());
        CHECK(*text == "health := 100");
    }

    TEST_CASE("Invalid identifiers are rejected") {
        SourceManager sources;

        FileID file;

        CHECK_FALSE(sources.IsValid(file));
        CHECK(sources.GetBuffer(file) == nullptr);
        CHECK_FALSE(sources.GetName(file).has_value());
        CHECK_FALSE(sources.GetText(file).has_value());
    }

    TEST_CASE("Empty sources remain distinguishable from invalid sources") {
        SourceManager sources;

        auto file = sources.AddBuffer("empty.mosh", "");

        REQUIRE(file.has_value());

        auto text = sources.GetText(*file);

        REQUIRE(text.has_value());
        CHECK(text->empty());
    }

    TEST_CASE("Source range extracts the expected text") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "health := 100");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 10}, 3};

        auto text = sources.GetText(range);

        REQUIRE(text.has_value());
        CHECK(*text == "100");
    }

    TEST_CASE("EOF is a valid source location") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceLocation eof{*file, 5};

        CHECK(sources.IsValid(eof));
    }

    TEST_CASE("Locations beyond EOF are invalid") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceLocation location{*file, 6};

        CHECK_FALSE(sources.IsValid(location));
    }

    TEST_CASE("Empty ranges at EOF are valid") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 5}, 0};

        auto text = sources.GetText(range);

        REQUIRE(text.has_value());
        CHECK(text->empty());
    }

    TEST_CASE("Ranges extending beyond EOF are rejected") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 3}, 5};

        CHECK_FALSE(sources.IsValid(range));
        CHECK_FALSE(sources.GetText(range).has_value());
    }

    TEST_CASE("Overflowing ranges are rejected") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        constexpr auto MaxOffset = std::numeric_limits<std::uint32_t>::max();

        SourceRange range{SourceLocation{*file, MaxOffset}, 10};

        CHECK_FALSE(range.IsValid());
        CHECK_FALSE(sources.IsValid(range));
        CHECK_FALSE(sources.GetText(range).has_value());
    }

    TEST_CASE("Registering sources preserves existing views") {
        SourceManager sources;

        auto file = sources.AddBuffer("first.mosh", "Hello");

        REQUIRE(file.has_value());

        auto original = sources.GetText(*file);

        REQUIRE(original.has_value());

        const auto* address = original->data();

        for (int i = 0; i < 1000; ++i) {
            REQUIRE(sources.AddBuffer("other.mosh", "Other").has_value());
        }

        auto current = sources.GetText(*file);

        REQUIRE(current.has_value());

        CHECK(current->data() == address);
        CHECK(*original == "Hello");
    }

    TEST_CASE("Failed file loading does not register a source") {
        SourceManager sources;

        auto result = sources.LoadFile("__moshiro_nonexistent_source_file__.mosh");

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error() == SourceManagerError::OpenFailed);
        CHECK(sources.GetFileCount() == 0);
    }

    TEST_CASE("Source manager resolves source positions") {
        SourceManager sources;

        auto file = sources.AddBuffer(
            "main.mosh",
            "health := 100\ndamage := 25"
        );

        REQUIRE(file.has_value());

        auto position = sources.GetPosition(SourceLocation{*file, 14});

        REQUIRE(position.has_value());

        CHECK(position->line == 2);
        CHECK(position->column == 1);
    }

    TEST_CASE("Source manager retrieves lines without line endings") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "First\r\nSecond\nThird");

        REQUIRE(file.has_value());

        CHECK(sources.GetLineText(*file, 1) == "First");
        CHECK(sources.GetLineText(*file, 2) == "Second");
        CHECK(sources.GetLineText(*file, 3) == "Third");
    }

    TEST_CASE("Source manager preserves empty lines") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "First\n\nThird\n");

        REQUIRE(file.has_value());

        CHECK(sources.GetLineText(*file, 2) == "");
        CHECK(sources.GetLineText(*file, 4) == "");
    }

    TEST_CASE("Source manager rejects invalid position queries") {
        SourceManager sources;

        CHECK_FALSE(sources.GetPosition(SourceLocation{}).has_value());
        CHECK_FALSE(sources.GetLineText(FileID{}, 1).has_value());
    }

    TEST_CASE("Source manager rejects invalid line numbers") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        CHECK_FALSE(sources.GetLineText(*file, 0).has_value());
        CHECK_FALSE(sources.GetLineText(*file, 2).has_value());
    }
}

static_assert(!std::is_copy_constructible_v<SourceManager>);
static_assert(!std::is_copy_assignable_v<SourceManager>);
static_assert(!std::is_move_constructible_v<SourceManager>);
static_assert(!std::is_move_assignable_v<SourceManager>);

} // namespace Moshiro

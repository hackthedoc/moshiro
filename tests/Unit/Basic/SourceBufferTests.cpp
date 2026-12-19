#include <Moshiro/Basic/SourceBuffer.hpp>

#include <doctest/doctest.h>

#include <string>
#include <type_traits>
#include <utility>

namespace Moshiro {

TEST_SUITE("Basic.SourceBuffer") {
    TEST_CASE("Empty source is valid") {
        auto result = SourceBuffer::FromMemory("");

        REQUIRE(result.has_value());

        CHECK(result->IsEmpty());
        CHECK(result->GetSize() == 0);
        CHECK(result->GetText().empty());
    }

    TEST_CASE("Source contents are preserved") {
        auto result = SourceBuffer::FromMemory("health := 100");

        REQUIRE(result.has_value());

        CHECK(result->GetText() == "health := 100");
        CHECK(result->GetSize() == 13);
        CHECK_FALSE(result->IsEmpty());
    }

    TEST_CASE("Line endings are preserved") {
        const std::string source = "first\r\nsecond\nthird\r\n";

        auto result = SourceBuffer::FromMemory(source);

        REQUIRE(result.has_value());

        CHECK(result->GetText() == source);
        CHECK(result->GetSize() == source.size());
    }

    TEST_CASE("Embedded null bytes are preserved") {
        const std::string source{"abc\0def", 7};

        auto result = SourceBuffer::FromMemory(source);

        REQUIRE(result.has_value());

        CHECK(result->GetSize() == 7);
        CHECK(result->GetText() == source);
        CHECK(result->GetText()[3] == '\0');
    }

    TEST_CASE("UTF-8 byte order mark is preserved") {
        const std::string source = "\xEF\xBB\xBF" "Hello";

        auto result = SourceBuffer::FromMemory(source);

        REQUIRE(result.has_value());

        CHECK(result->GetSize() == 8);
        CHECK(result->GetText() == source);
    }

    TEST_CASE("Source owns its contents independently") {
        std::string source = "Original";

        auto result = SourceBuffer::FromMemory(source);

        REQUIRE(result.has_value());

        source = "Modified";

        CHECK(result->GetText() == "Original");
    }

    TEST_CASE("Moving a source buffer preserves its contents") {
        auto result = SourceBuffer::FromMemory("Hello");

        REQUIRE(result.has_value());

        SourceBuffer buffer = std::move(result.value());

        CHECK(buffer.GetText() == "Hello");
    }

    TEST_CASE("Text access does not copy source contents") {
        auto result = SourceBuffer::FromMemory("Hello");

        REQUIRE(result.has_value());

        CHECK(result->GetText().data() == result->GetData());
    }

    TEST_CASE("Missing file produces an error") {
        auto result = SourceBuffer::FromFile(
            "__moshiro_nonexistent_source_file__.mosh"
        );

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error() == SourceBufferError::OpenFailed);
    }
}

static_assert(!std::is_default_constructible_v<SourceBuffer>);
static_assert(!std::is_copy_constructible_v<SourceBuffer>);
static_assert(!std::is_copy_assignable_v<SourceBuffer>);

static_assert(std::is_nothrow_move_constructible_v<SourceBuffer>);
static_assert(!std::is_move_assignable_v<SourceBuffer>);

} // namespace Moshiro

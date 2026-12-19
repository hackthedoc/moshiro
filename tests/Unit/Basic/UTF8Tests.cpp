#include <moshiro/Basic/UTF8.hpp>

#include <doctest/doctest.h>

#include <string_view>

namespace Moshiro {

TEST_SUITE("Basic.UTF8") {
    TEST_CASE("ASCII characters decode correctly") {
        auto result = UTF8::Decode("A");

        REQUIRE(result.has_value());

        CHECK(result->value == U'A');
        CHECK(result->width == 1);
    }

    TEST_CASE("Two-byte sequences decode correctly") {
        auto result = UTF8::Decode("\xC3\xA9");

        REQUIRE(result.has_value());

        CHECK(result->value == 0x00E9);
        CHECK(result->width == 2);
    }

    TEST_CASE("Three-byte sequences decode correctly") {
        auto result = UTF8::Decode("\xE2\x82\xAC");

        REQUIRE(result.has_value());

        CHECK(result->value == 0x20AC);
        CHECK(result->width == 3);
    }

    TEST_CASE("Four-byte sequences decode correctly") {
        auto result = UTF8::Decode("\xF0\x9F\x8D\x84");

        REQUIRE(result.has_value());

        CHECK(result->value == 0x1F344);
        CHECK(result->width == 4);
    }

    TEST_CASE("Maximum Unicode scalar value is accepted") {
        auto result = UTF8::Decode("\xF4\x8F\xBF\xBF");

        REQUIRE(result.has_value());

        CHECK(result->value == 0x10FFFF);
        CHECK(result->width == 4);
    }

    TEST_CASE("Empty input cannot be decoded") {
        auto result = UTF8::Decode("");

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error() == UTF8::Error::UnexpectedEnd);
    }

    TEST_CASE("Empty source is valid UTF-8") {
        CHECK(UTF8::Validate("").has_value());
    }

    TEST_CASE("Embedded null bytes are valid UTF-8") {
        const std::string_view text{"A\0B", 3};

        CHECK(UTF8::Validate(text).has_value());
    }

    TEST_CASE("Standalone continuation bytes are rejected") {
        auto result = UTF8::Decode("\x80");

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error() == UTF8::Error::InvalidLead);
    }

    TEST_CASE("Invalid leading bytes are rejected") {
        CHECK_FALSE(UTF8::Decode("\xC0\x80").has_value());
        CHECK_FALSE(UTF8::Decode("\xC1\xBF").has_value());
        CHECK_FALSE(UTF8::Decode("\xF5\x80\x80\x80").has_value());
        CHECK_FALSE(UTF8::Decode("\xFF").has_value());
    }

    TEST_CASE("Invalid continuation bytes are rejected") {
        auto result = UTF8::Decode("\xE2\x28\xA1");

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error() == UTF8::Error::InvalidContinuation);
    }

    TEST_CASE("Truncated sequences are rejected") {
        CHECK_FALSE(UTF8::Decode("\xC3").has_value());
        CHECK_FALSE(UTF8::Decode("\xE2\x82").has_value());
        CHECK_FALSE(UTF8::Decode("\xF0\x9F\x8D").has_value());
    }

    TEST_CASE("Overlong encodings are rejected") {
        auto result = UTF8::Decode("\xE0\x80\x80");

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error() == UTF8::Error::Overlong);
    }

    TEST_CASE("UTF-16 surrogate values are rejected") {
        auto result = UTF8::Decode("\xED\xA0\x80");

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error() == UTF8::Error::InvalidScalar);
    }

    TEST_CASE("Values above U+10FFFF are rejected") {
        auto result = UTF8::Decode("\xF4\x90\x80\x80");

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error() == UTF8::Error::InvalidScalar);
    }

    TEST_CASE("UTF-8 BOM is detected") {
        CHECK(UTF8::HasBOM("\xEF\xBB\xBF"));
        CHECK(UTF8::HasBOM("\xEF\xBB\xBF" "Hello"));
        CHECK_FALSE(UTF8::HasBOM("Hello"));
        CHECK_FALSE(UTF8::HasBOM(""));
    }

    TEST_CASE("Mixed UTF-8 content is accepted") {
        auto result = UTF8::Validate(
            "Hello \xC3\xA9 \xE2\x82\xAC \xF0\x9F\x8D\x84"
        );

        CHECK(result.has_value());
    }

    TEST_CASE("Validation reports the first invalid sequence") {
        auto result = UTF8::Validate("Hello\xFF");

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error().offset == 5);
        CHECK(result.error().reason == UTF8::Error::InvalidLead);
    }

    TEST_CASE("Error offsets account for multibyte characters") {
        auto result = UTF8::Validate("A\xC3\xA9\xFF");

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error().offset == 3);
    }
}

static_assert(UTF8::IsScalar(0x0000));
static_assert(UTF8::IsScalar(0xD7FF));
static_assert(!UTF8::IsScalar(0xD800));
static_assert(!UTF8::IsScalar(0xDFFF));
static_assert(UTF8::IsScalar(0xE000));
static_assert(UTF8::IsScalar(0x10FFFF));
static_assert(!UTF8::IsScalar(0x110000));

static_assert(UTF8::Validate("Moshiro").has_value());
static_assert(!UTF8::Validate("\xFF").has_value());

} // namespace Moshiro

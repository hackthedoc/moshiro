#include <Moshiro/Lex/EscapeSequence.hpp>

#include <doctest/doctest.h>
#include <string_view>

namespace Moshiro {
namespace {

static_assert(EscapeSequence::Decode(R"(\n)", EscapeSequence::Context::String)->value == U'\n');

static_assert(EscapeSequence::Decode(R"(\\)", EscapeSequence::Context::Character)->width == 2);

static_assert(!EscapeSequence::Decode(R"(\q)", EscapeSequence::Context::String).has_value());

static_assert(
    !EscapeSequence::Decode(R"(\n)", EscapeSequence::Context::QuotedIdentifier).has_value());

} // namespace

TEST_SUITE("Lex.EscapeSequence") {
    TEST_CASE("Simple escapes decode to Unicode scalar values") {
        using namespace EscapeSequence;

        struct TestCase {
            std::string_view source;
            char32_t value;
        };

        constexpr TestCase cases[] = {
            {R"(\n)", U'\n'},
            {R"(\r)", U'\r'},
            {R"(\t)", U'\t'},
            {R"(\0)", U'\0'},
            {R"(\\)", U'\\'},
            {R"(\")", U'"'},
            {R"(\')", U'\''},
        };

        for (const auto context : {Context::Character, Context::String}) {
            for (const auto& test : cases) {
                CAPTURE(test.source);

                const auto result = Decode(test.source, context);

                REQUIRE(result.has_value());

                CHECK(result->value == test.value);
                CHECK(result->width == 2);
                CHECK(result->kind == Kind::Scalar);
            }
        }
    }

    TEST_CASE("Simple escapes consume exactly one escape sequence") {
        using namespace EscapeSequence;

        const auto result = Decode(R"(\nHello)", Context::String);

        REQUIRE(result.has_value());

        CHECK(result->value == U'\n');
        CHECK(result->width == 2);
        CHECK(result->kind == Kind::Scalar);
    }

    TEST_CASE("Quoted identifiers accept escaped quotes and backslashes") {
        using namespace EscapeSequence;

        const auto quote = Decode(R"(\")", Context::QuotedIdentifier);
        const auto slash = Decode(R"(\\)", Context::QuotedIdentifier);

        REQUIRE(quote.has_value());
        REQUIRE(slash.has_value());

        CHECK(quote->value == U'"');
        CHECK(quote->width == 2);

        CHECK(slash->value == U'\\');
        CHECK(slash->width == 2);
    }

    TEST_CASE("Quoted identifiers reject additional escape sequences") {
        using namespace EscapeSequence;

        constexpr std::string_view cases[] = {
            R"(\n)",
            R"(\r)",
            R"(\t)",
            R"(\0)",
            R"(\')",
            R"(\x41)",
            R"(\u{41})",
        };

        for (const auto source : cases) {
            CAPTURE(source);

            const auto result = Decode(source, Context::QuotedIdentifier);

            REQUIRE_FALSE(result.has_value());

            CHECK(result.error().error == Error::UnknownEscape);
            CHECK(result.error().width == 2);
        }
    }

    TEST_CASE("Incomplete escapes preserve physical line endings") {
        using namespace EscapeSequence;

        constexpr std::string_view cases[] = {
            "\\",
            "\\\n",
            "\\\r",
            "\\\r\n",
        };

        for (const auto source : cases) {
            CAPTURE(source);

            const auto result = Decode(source, Context::String);

            REQUIRE_FALSE(result.has_value());

            CHECK(result.error().error == Error::IncompleteEscape);
            CHECK(result.error().width == 1);
        }
    }

    TEST_CASE("Unknown escapes consume one complete Unicode scalar") {
        using namespace EscapeSequence;

        struct TestCase {
            std::string_view source;
            std::size_t width;
        };

        constexpr TestCase cases[] = {
            {R"(\q)", 2},
            {"\\\xC3\xA9", 3},
            {"\\\xE3\x81\x82", 4},
            {"\\\xF0\x9F\x8D\x84", 5},
        };

        for (const auto& test : cases) {
            CAPTURE(test.source);

            const auto result = Decode(test.source, Context::String);

            REQUIRE_FALSE(result.has_value());

            CHECK(result.error().error == Error::UnknownEscape);
            CHECK(result.error().width == test.width);
        }
    }

    TEST_CASE("Unknown escapes preserve subsequent text") {
        using namespace EscapeSequence;

        const auto result = Decode(R"(\qHello)", Context::String);

        REQUIRE_FALSE(result.has_value());

        CHECK(result.error().error == Error::UnknownEscape);
        CHECK(result.error().width == 2);
    }
}

} // namespace Moshiro

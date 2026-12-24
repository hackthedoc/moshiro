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

static_assert(EscapeSequence::Decode(R"(\x41)", EscapeSequence::Context::String)->value == U'A');

static_assert(EscapeSequence::Decode(R"(\xFF)", EscapeSequence::Context::String)->kind
              == EscapeSequence::Kind::Byte);

static_assert(!EscapeSequence::Decode(R"(\x80)", EscapeSequence::Context::Character).has_value());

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

    TEST_CASE("Hexadecimal digit conversion") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            const int value = CharInfo::HexDigitValue(c);

            CHECK((value >= 0) == CharInfo::IsHexDigit(c));

            if (value >= 0) {
                CHECK(value <= 15);
            } else {
                CHECK(value == -1);
            }
        }

        CHECK(CharInfo::HexDigitValue('0') == 0);
        CHECK(CharInfo::HexDigitValue('9') == 9);
        CHECK(CharInfo::HexDigitValue('A') == 10);
        CHECK(CharInfo::HexDigitValue('F') == 15);
        CHECK(CharInfo::HexDigitValue('a') == 10);
        CHECK(CharInfo::HexDigitValue('f') == 15);
    }

    TEST_CASE("Hexadecimal escapes decode to bytes") {
        using namespace EscapeSequence;

        struct TestCase {
            std::string_view source;
            char32_t value;
        };

        constexpr TestCase cases[] = {
            {R"(\x00)", 0x00},
            {R"(\x01)", 0x01},
            {R"(\x09)", 0x09},
            {R"(\x0A)", 0x0A},
            {R"(\x41)", 0x41},
            {R"(\x7F)", 0x7F},
            {R"(\x80)", 0x80},
            {R"(\xAf)", 0xAF},
            {R"(\xff)", 0xFF},
            {R"(\xFF)", 0xFF},
        };

        for (const auto& test : cases) {
            CAPTURE(test.source);

            const auto result = Decode(test.source, Context::String);

            REQUIRE(result.has_value());

            CHECK(result->value == test.value);
            CHECK(result->width == 4);
            CHECK(result->kind == Kind::Byte);
        }
    }

    TEST_CASE("Hexadecimal escapes consume exactly two digits") {
        using namespace EscapeSequence;

        const auto result = Decode(R"(\x4142)", Context::String);

        REQUIRE(result.has_value());

        CHECK(result->value == 0x41);
        CHECK(result->width == 4);
        CHECK(result->kind == Kind::Byte);
    }

    TEST_CASE("Malformed hexadecimal escapes preserve recovery boundaries") {
        using namespace EscapeSequence;

        struct TestCase {
            std::string_view source;
            std::size_t width;
        };

        constexpr TestCase cases[] = {
            {R"(\x)", 2},
            {R"(\x4)", 3},
            {R"(\xGG)", 2},
            {R"(\x4G)", 3},
            {R"(\x")", 2},
            {R"(\x4")", 3},
            {R"(\x')", 2},
            {R"(\x4')", 3},
            {R"(\x\)", 2},
            {"\\x\n", 2},
            {"\\x4\r\n", 3},
        };

        for (const auto context : {Context::Character, Context::String}) {
            for (const auto& test : cases) {
                CAPTURE(test.source);

                const auto result = Decode(test.source, context);

                REQUIRE_FALSE(result.has_value());

                CHECK(result.error().error == Error::InvalidHexadecimalEscape);
                CHECK(result.error().width == test.width);
            }
        }
    }

    TEST_CASE("All hexadecimal byte values obey context restrictions") {
        using namespace EscapeSequence;

        constexpr std::string_view digits = "0123456789ABCDEF";

        for (unsigned value = 0; value <= 0xFF; ++value) {
            CAPTURE(value);

            const char source[] = {
                '\\',
                'x',
                digits[value >> 4u],
                digits[value & 0x0Fu],
            };

            const std::string_view text{source, 4};

            const auto stringResult = Decode(text, Context::String);

            REQUIRE(stringResult.has_value());

            CHECK(stringResult->value == value);
            CHECK(stringResult->width == 4);
            CHECK(stringResult->kind == Kind::Byte);

            const auto characterResult = Decode(text, Context::Character);

            if (value <= 0x7F) {
                REQUIRE(characterResult.has_value());

                CHECK(characterResult->value == value);
                CHECK(characterResult->width == 4);
                CHECK(characterResult->kind == Kind::Byte);
            } else {
                REQUIRE_FALSE(characterResult.has_value());

                CHECK(characterResult.error().error == Error::NonASCIICharacterEscape);

                CHECK(characterResult.error().width == 4);
            }

            const auto identifierResult = Decode(text, Context::QuotedIdentifier);

            REQUIRE_FALSE(identifierResult.has_value());

            CHECK(identifierResult.error().error == Error::UnknownEscape);
            CHECK(identifierResult.error().width == 2);
        }
    }
}

} // namespace Moshiro

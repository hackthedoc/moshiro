#include <Moshiro/Lex/CharInfo.hpp>

#include <doctest/doctest.h>
#include <limits>
#include <string_view>

namespace Moshiro {
namespace {

constexpr std::string_view UppercaseLetters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

constexpr std::string_view LowercaseLetters = "abcdefghijklmnopqrstuvwxyz";

constexpr std::string_view DecimalDigits = "0123456789";

constexpr std::string_view BinaryDigits = "01";

constexpr std::string_view OctalDigits = "01234567";

constexpr std::string_view HexDigits = "0123456789ABCDEFabcdef";

constexpr std::string_view IdentifierStarts = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                              "abcdefghijklmnopqrstuvwxyz"
                                              "_";

constexpr std::string_view IdentifierContinuations = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                                     "abcdefghijklmnopqrstuvwxyz"
                                                     "_0123456789";

[[nodiscard]]
constexpr bool Contains(std::string_view characters, int c) noexcept {
    return c >= 0 && c <= 255 && characters.contains(static_cast<char>(c));
}

} // namespace

TEST_SUITE("Lex.CharInfo") {
    TEST_CASE("ASCII classification covers exactly seven-bit values") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            const bool expected = c >= 0 && c < 128;

            CHECK(CharInfo::IsASCII(c) == expected);
        }
    }

    TEST_CASE("Uppercase letters match the ASCII alphabet") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            CHECK(CharInfo::IsUppercaseLetter(c) == Contains(UppercaseLetters, c));
        }
    }

    TEST_CASE("Lowercase letters match the ASCII alphabet") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            CHECK(CharInfo::IsLowercaseLetter(c) == Contains(LowercaseLetters, c));
        }
    }

    TEST_CASE("Letters include both ASCII letter cases") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            const bool expected = Contains(UppercaseLetters, c) || Contains(LowercaseLetters, c);

            CHECK(CharInfo::IsLetter(c) == expected);
        }
    }

    TEST_CASE("Decimal digits match the decimal alphabet") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            CHECK(CharInfo::IsDecimalDigit(c) == Contains(DecimalDigits, c));
        }
    }

    TEST_CASE("Binary digits match the binary alphabet") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            CHECK(CharInfo::IsBinaryDigit(c) == Contains(BinaryDigits, c));
        }
    }

    TEST_CASE("Octal digits match the octal alphabet") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            CHECK(CharInfo::IsOctalDigit(c) == Contains(OctalDigits, c));
        }
    }

    TEST_CASE("Hexadecimal digits accept both letter cases") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            CHECK(CharInfo::IsHexDigit(c) == Contains(HexDigits, c));
        }
    }

    TEST_CASE("Identifier starts follow the lexical grammar") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            CHECK(CharInfo::IsIdentifierStart(c) == Contains(IdentifierStarts, c));
        }
    }

    TEST_CASE("Identifier continuations follow the lexical grammar") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            CHECK(CharInfo::IsIdentifierContinuation(c) == Contains(IdentifierContinuations, c));
        }
    }

    TEST_CASE("Every identifier start is a valid continuation") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            if (CharInfo::IsIdentifierStart(c)) {
                CHECK(CharInfo::IsIdentifierContinuation(c));
            }
        }
    }

    TEST_CASE("Horizontal whitespace contains only spaces and tabs") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            const bool expected = c == ' ' || c == '\t';

            CHECK(CharInfo::IsHorizontalWhitespace(c) == expected);
        }
    }

    TEST_CASE("Line ending recognition accepts LF and CR prefixes") {
        for (int c = -1; c <= 255; ++c) {
            CAPTURE(c);

            const bool expected = c == '\n' || c == '\r';

            CHECK(CharInfo::IsLineEndingStart(c) == expected);
        }
    }

    TEST_CASE("EOF belongs to no character class") {
        constexpr int eof = -1;

        CHECK_FALSE(CharInfo::IsASCII(eof));
        CHECK_FALSE(CharInfo::IsLetter(eof));
        CHECK_FALSE(CharInfo::IsUppercaseLetter(eof));
        CHECK_FALSE(CharInfo::IsLowercaseLetter(eof));
        CHECK_FALSE(CharInfo::IsDecimalDigit(eof));
        CHECK_FALSE(CharInfo::IsBinaryDigit(eof));
        CHECK_FALSE(CharInfo::IsOctalDigit(eof));
        CHECK_FALSE(CharInfo::IsHexDigit(eof));
        CHECK_FALSE(CharInfo::IsIdentifierStart(eof));
        CHECK_FALSE(CharInfo::IsIdentifierContinuation(eof));
        CHECK_FALSE(CharInfo::IsHorizontalWhitespace(eof));
        CHECK_FALSE(CharInfo::IsLineEndingStart(eof));
    }

    TEST_CASE("Classification handles integers outside the byte range") {
        constexpr int minimum = std::numeric_limits<int>::min();
        constexpr int maximum = std::numeric_limits<int>::max();

        CHECK_FALSE(CharInfo::IsASCII(minimum));
        CHECK_FALSE(CharInfo::IsASCII(maximum));

        CHECK_FALSE(CharInfo::IsLetter(minimum));
        CHECK_FALSE(CharInfo::IsLetter(maximum));

        CHECK_FALSE(CharInfo::IsDecimalDigit(minimum));
        CHECK_FALSE(CharInfo::IsDecimalDigit(maximum));

        CHECK_FALSE(CharInfo::IsIdentifierContinuation(minimum));
        CHECK_FALSE(CharInfo::IsIdentifierContinuation(maximum));
    }

    TEST_CASE("Character classification supports constant evaluation") {
        static_assert(CharInfo::IsASCII('A'));
        static_assert(CharInfo::IsLetter('z'));
        static_assert(CharInfo::IsUppercaseLetter('Z'));
        static_assert(CharInfo::IsLowercaseLetter('a'));

        static_assert(CharInfo::IsDecimalDigit('9'));
        static_assert(CharInfo::IsBinaryDigit('1'));
        static_assert(CharInfo::IsOctalDigit('7'));
        static_assert(CharInfo::IsHexDigit('F'));

        static_assert(CharInfo::IsIdentifierStart('_'));
        static_assert(CharInfo::IsIdentifierContinuation('0'));

        static_assert(CharInfo::IsHorizontalWhitespace('\t'));
        static_assert(CharInfo::IsLineEndingStart('\n'));

        static_assert(!CharInfo::IsIdentifierStart('0'));
        static_assert(!CharInfo::IsBinaryDigit('2'));
        static_assert(!CharInfo::IsOctalDigit('8'));
        static_assert(!CharInfo::IsHexDigit('G'));
        static_assert(!CharInfo::IsASCII(-1));
    }
}

} // namespace Moshiro

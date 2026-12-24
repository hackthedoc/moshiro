#pragma once

#include "Moshiro/Basic/Assert.hpp"
#include "Moshiro/Basic/UTF8.hpp"
#include "Moshiro/Lex/CharInfo.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string_view>

namespace Moshiro::EscapeSequence {

enum class Context : std::uint8_t {
    Character,
    String,
    QuotedIdentifier,
};

enum class Kind : std::uint8_t {
    Scalar,
    Byte,
};

struct Decoded {
    char32_t value;
    std::size_t width;
    Kind kind;
};

enum class Error : std::uint8_t {
    IncompleteEscape,
    UnknownEscape,
    InvalidHexadecimalEscape,
    MissingUnicodeOpeningBrace,
    MissingUnicodeClosingBrace,
    EmptyUnicodeEscape,
    InvalidUnicodeDigit,
    TooManyUnicodeDigits,
    InvalidUnicodeScalar,
    NonASCIICharacterEscape,
};

struct Failure {
    Error error;
    std::size_t width;
};

[[nodiscard]]
constexpr std::expected<Decoded, Failure> Decode(std::string_view text, Context context) noexcept {
    MOSHIRO_ASSERT(!text.empty() && text.front() == '\\', "Expected an escape sequence beginning with a backslash");

    if (text.size() < 2 || CharInfo::IsLineEndingStart(text[1])) {
        return std::unexpected(Failure{Error::IncompleteEscape, 1});
    }

    const char current = text[1];

    switch (current) {
    case '\\':
        return Decoded{U'\\', 2, Kind::Scalar};

    case '"':
        return Decoded{U'"', 2, Kind::Scalar};

    default:
        break;
    }

    if (context != Context::QuotedIdentifier) {
        switch (current) {
        case 'n':
            return Decoded{U'\n', 2, Kind::Scalar};

        case 'r':
            return Decoded{U'\r', 2, Kind::Scalar};

        case 't':
            return Decoded{U'\t', 2, Kind::Scalar};

        case '0':
            return Decoded{U'\0', 2, Kind::Scalar};

        case '\'':
            return Decoded{U'\'', 2, Kind::Scalar};

        default:
            break;
        }
    }

    const auto decoded = UTF8::Decode(text.substr(1));

    if (!decoded) {
        MOSHIRO_UNREACHABLE("Invalid UTF-8 in validated escape sequence");
    }

    return std::unexpected(Failure{Error::UnknownEscape, 1uz + decoded->width});
}

} // namespace Moshiro::EscapeSequence

#pragma once

namespace Moshiro::CharInfo {

[[nodiscard]]
constexpr bool IsASCII(int c) noexcept {
    return c >= 0 && c <= 0x7F;
}

[[nodiscard]]
constexpr bool IsUppercaseLetter(int c) noexcept {
    return c >= 'A' && c <= 'Z';
}

[[nodiscard]]
constexpr bool IsLowercaseLetter(int c) noexcept {
    return c >= 'a' && c <= 'z';
}

[[nodiscard]]
constexpr bool IsLetter(int c) noexcept {
    return IsUppercaseLetter(c) || IsLowercaseLetter(c);
}

[[nodiscard]]
constexpr bool IsDecimalDigit(int c) noexcept {
    return c >= '0' && c <= '9';
}

[[nodiscard]]
constexpr bool IsBinaryDigit(int c) noexcept {
    return c == '0' || c == '1';
}

[[nodiscard]]
constexpr bool IsOctalDigit(int c) noexcept {
    return c >= '0' && c <= '7';
}

[[nodiscard]]
constexpr bool IsHexDigit(int c) noexcept {
    return IsDecimalDigit(c) || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

[[nodiscard]]
constexpr int HexDigitValue(int c) noexcept {
    if (IsDecimalDigit(c)) {
        return c - '0';
    }

    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }

    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }

    return -1;
}

[[nodiscard]]
constexpr bool IsIdentifierStart(int c) noexcept {
    return IsLetter(c) || c == '_';
}

[[nodiscard]]
constexpr bool IsIdentifierContinuation(int c) noexcept {
    return IsIdentifierStart(c) || IsDecimalDigit(c);
}

[[nodiscard]]
constexpr bool IsHorizontalWhitespace(int c) noexcept {
    return c == ' ' || c == '\t';
}

[[nodiscard]]
constexpr bool IsLineEndingStart(int c) noexcept {
    return c == '\n' || c == '\r';
}

} // namespace Moshiro::CharInfo

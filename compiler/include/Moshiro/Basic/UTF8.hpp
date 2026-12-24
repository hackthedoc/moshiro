#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string_view>

namespace Moshiro::UTF8 {

struct Decoded {
    char32_t value;
    std::uint8_t width;
};

enum class Error : std::uint8_t {
    UnexpectedEnd,
    InvalidLead,
    InvalidContinuation,
    Overlong,
    InvalidScalar,
};

struct Failure {
    std::size_t offset;
    Error reason;
};

inline constexpr std::string_view BOM = "\xEF\xBB\xBF";

[[nodiscard]]
constexpr bool HasBOM(std::string_view text) noexcept {
    return text.starts_with(BOM);
}

[[nodiscard]]
constexpr bool IsScalar(char32_t value) noexcept {
    return value <= 0x10FFFF && (value < 0xD800 || value > 0xDFFF);
}

[[nodiscard]]
constexpr std::expected<Decoded, Error> Decode(std::string_view text) noexcept {
    if (text.empty()) {
        return std::unexpected(Error::UnexpectedEnd);
    }

    const std::uint8_t lead = static_cast<std::uint8_t>(text.front());

    if (lead < 0x80u) {
        return Decoded{lead, 1};
    }

    if (lead < 0xC2u || lead > 0xF4u) {
        return std::unexpected(Error::InvalidLead);
    }

    const std::uint8_t width = lead < 0xE0u ? 2 : (lead < 0xF0u ? 3 : 4);

    if (text.size() < width) {
        return std::unexpected(Error::UnexpectedEnd);
    }

    char32_t value = lead & (0x7Fu >> width);

    for (std::size_t i = 1; i < width; i++) {
        const std::uint8_t byte = static_cast<std::uint8_t>(text[i]);

        if ((byte & 0xC0u) != 0x80u) {
            return std::unexpected(Error::InvalidContinuation);
        }

        value = (value << 6u) | (byte & 0x3Fu);
    }

    if ((width == 3 && value < 0x800) || (width == 4 && value < 0x10000)) {
        return std::unexpected(Error::Overlong);
    }

    if (!IsScalar(value)) {
        return std::unexpected(Error::InvalidScalar);
    }

    return Decoded{value, width};
}

[[nodiscard]]
constexpr std::expected<void, Failure> Validate(std::string_view text) noexcept {
    const auto size = text.size();

    while (!text.empty()) {
        const auto result = Decode(text);

        if (!result) {
            return std::unexpected(Failure{
                size - text.size(),
                result.error()
            });
        }

        text.remove_prefix(result->width);
    }

    return {};
}

} // namespace Moshiro::UTF8

#pragma once

#include "Moshiro/Basic/FileID.hpp"

#include <cstdint>
#include <type_traits>

namespace Moshiro {

class SourceLocation {
public:
    constexpr SourceLocation() noexcept = default;

    constexpr SourceLocation(FileID file, std::uint32_t offset) noexcept : file(file), offset(offset) {}

    [[nodiscard]]
    constexpr FileID GetFileID() const noexcept {
        return file;
    }

    [[nodiscard]]
    constexpr std::uint32_t GetOffset() const noexcept {
        return offset;
    }

    [[nodiscard]]
    constexpr bool IsValid() const noexcept {
        return file.IsValid();
    }

    [[nodiscard]]
    constexpr explicit operator bool() const noexcept {
        return IsValid();
    }

    constexpr bool operator==(const SourceLocation&) const noexcept = default;

private:
    FileID file;
    std::uint32_t offset = 0;
};

static_assert(sizeof(SourceLocation) == 8);
static_assert(std::is_trivially_copyable_v<SourceLocation>);
static_assert(std::is_standard_layout_v<SourceLocation>);

} // namespace Moshiro

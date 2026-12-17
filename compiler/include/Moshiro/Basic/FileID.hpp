#pragma once

#include <cstdint>
#include <type_traits>

namespace Moshiro {

class SourceManager;

class FileID {
public:
    constexpr FileID() noexcept = default;

    [[nodiscard]]
    constexpr bool IsValid() const noexcept {
        return value != 0;
    }

    [[nodiscard]]
    constexpr std::uint32_t GetValue() const noexcept {
        return value;
    }

    [[nodiscard]]
    constexpr explicit operator bool() const noexcept {
        return IsValid();
    }

    constexpr bool operator==(const FileID&) const noexcept = default;

private:
    friend class SourceManager;

    constexpr explicit FileID(std::uint32_t value) noexcept : value(value) {}

    std::uint32_t value = 0;
};

static_assert(sizeof(FileID) == 4);
static_assert(std::is_trivially_copyable_v<FileID>);
static_assert(std::is_standard_layout_v<FileID>);

} // namespace Moshiro

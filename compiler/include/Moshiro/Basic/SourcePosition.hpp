#pragma once

#include <cstdint>
#include <type_traits>

namespace Moshiro {

struct SourcePosition {
    std::uint64_t line = 0;
    std::uint64_t column = 0;

    [[nodiscard]]
    constexpr bool IsValid() const noexcept {
        return line != 0 && column != 0;
    }

    constexpr bool operator==(const SourcePosition&) const noexcept = default;
};

static_assert(std::is_trivially_copyable_v<SourcePosition>);
static_assert(std::is_standard_layout_v<SourcePosition>);

} // Moshiro

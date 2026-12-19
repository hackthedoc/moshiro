#pragma once

#include "Moshiro/Basic/SourceLocation.hpp"

#include <cstdint>
#include <limits>
#include <type_traits>


namespace Moshiro {

class SourceRange {
public:
    constexpr SourceRange() noexcept = default;

    constexpr SourceRange(SourceLocation begin, std::uint32_t length) noexcept
        : begin(begin), length(length) {}

    [[nodiscard]]
    constexpr SourceLocation GetBegin() const noexcept {
        return begin;
    }

    [[nodiscard]]
    constexpr SourceLocation GetEnd() const noexcept {
        if (!HasRepresentableEnd()) {
            return SourceLocation{};
        }
        return SourceLocation{GetFileID(), begin.GetOffset() + length};
    }

    [[nodiscard]]
    constexpr FileID GetFileID() const noexcept {
        return begin.GetFileID();
    }

    [[nodiscard]]
    constexpr std::uint32_t GetLength() const noexcept {
        return length;
    }

    [[nodiscard]]
    constexpr bool IsEmpty() const noexcept {
        return length == 0;
    }

    [[nodiscard]]
    constexpr bool IsValid() const noexcept {
        return begin.IsValid() && HasRepresentableEnd();
    }

    [[nodiscard]]
    constexpr bool Contains(SourceLocation location) const noexcept {
        if (!IsValid() || GetFileID() != location.GetFileID()) {
            return false;
        }

        return location.GetOffset() >= begin.GetOffset()
               && location.GetOffset() < GetEnd().GetOffset();
    }

    [[nodiscard]]
    constexpr bool Contains(SourceRange other) const noexcept {
        if (!IsValid() || !other.IsValid() || GetFileID() != other.GetFileID()) {
            return false;
        }

        return other.GetBegin().GetOffset() >= begin.GetOffset()
               && other.GetEnd().GetOffset() <= GetEnd().GetOffset();
    }

    [[nodiscard]]
    constexpr bool Overlaps(SourceRange other) const noexcept {
        if (!IsValid() || !other.IsValid() || GetFileID() != other.GetFileID()) {
            return false;
        }

        if (IsEmpty() || other.IsEmpty()) {
            return false;
        }

        return begin.GetOffset() < other.GetEnd().GetOffset()
               && other.GetBegin().GetOffset() < GetEnd().GetOffset();
    }

    [[nodiscard]]
    constexpr explicit operator bool() const noexcept {
        return IsValid();
    }

    constexpr bool operator==(const SourceRange&) const noexcept = default;

private:
    [[nodiscard]]
    constexpr bool HasRepresentableEnd() const noexcept {
        return length <= std::numeric_limits<std::uint32_t>::max() - begin.GetOffset();
    }

private:
    SourceLocation begin;
    std::uint32_t length = 0;
};

static_assert(sizeof(SourceRange) == 12);
static_assert(std::is_trivially_copyable_v<SourceRange>);
static_assert(std::is_standard_layout_v<SourceRange>);

} // namespace Moshiro

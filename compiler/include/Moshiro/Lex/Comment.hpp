#pragma once

#include "Moshiro/Basic/SourceRange.hpp"

#include <cstdint>
#include <type_traits>

namespace Moshiro {

enum class CommentKind : std::uint8_t {
    Line,
    Block,
    DocumentationLine,
    DocumentationBlock,
};

struct Comment {
    SourceRange range;
    CommentKind kind = CommentKind::Line;

    [[nodiscard]]
    constexpr bool IsDocumentation() const noexcept {
        return kind == CommentKind::DocumentationLine || kind == CommentKind::DocumentationBlock;
    }

    [[nodiscard]]
    constexpr bool IsLine() const noexcept {
        return kind == CommentKind::Line || kind == CommentKind::DocumentationLine;
    }

    [[nodiscard]]
    constexpr bool IsBlock() const noexcept {
        return kind == CommentKind::Block || kind == CommentKind::DocumentationBlock;
    }

    constexpr bool operator==(const Comment&) const noexcept = default;
};

static_assert(sizeof(CommentKind) == 1);
static_assert(sizeof(Comment) == 16);
static_assert(std::is_trivially_copyable_v<Comment>);
static_assert(std::is_standard_layout_v<Comment>);

} // namespace Moshiro

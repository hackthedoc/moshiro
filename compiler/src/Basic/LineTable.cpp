#include "Moshiro/Basic/LineTable.hpp"
#include "Moshiro/Basic/SourcePosition.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>

namespace Moshiro {

LineTable::LineTable(const SourceBuffer& buffer) : sourceSize(buffer.GetSize()) {
    const auto text = buffer.GetText();

    lineStarts.push_back(0);

    for (std::size_t i = 0; i < text.size(); i++) {
        if (text[i] == '\n') {
            lineStarts.push_back(static_cast<std::uint32_t>(i+1));
        }
    }
}

std::optional<SourcePosition> LineTable::GetPosition(std::uint32_t offset) const noexcept {
    if (offset > sourceSize || lineStarts.empty()) {
        return std::nullopt;
    }

    const auto it = std::upper_bound(lineStarts.begin(), lineStarts.end(), offset);
    const auto line = static_cast<std::uint64_t>(std::distance(lineStarts.begin(), it));
    const auto lineStart = *std::prev(it);
    const auto column = static_cast<std::uint64_t>(offset - lineStart) + 1;

    return SourcePosition{line, column};
}

std::optional<std::uint32_t> LineTable::GetLineStart(std::uint64_t line) const noexcept {
    if (line == 0 || line > lineStarts.size()) {
        return std::nullopt;
    }

    return lineStarts[static_cast<std::size_t>(line-1)];
}

} // Moshiro

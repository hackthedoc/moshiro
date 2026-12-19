#pragma once

#include "Moshiro/Basic/SourceBuffer.hpp"
#include "Moshiro/Basic/SourcePosition.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace Moshiro {

class LineTable {
public:
    explicit LineTable(const SourceBuffer& buffer);

    [[nodiscard]]
    std::size_t GetLineCount() const noexcept {
        return lineStarts.size();
    }

    [[nodiscard]]
    std::optional<SourcePosition> GetPosition(std::uint32_t offset) const noexcept;

    [[nodiscard]]
    std::optional<std::uint32_t> GetLineStart(std::uint64_t line) const noexcept;

private:
    std::vector<std::uint32_t> lineStarts;
    std::uint32_t sourceSize = 0;
};

} // namespace Moshiro

#pragma once

#include "TokenKind.hpp"

#include <string_view>

namespace Moshiro {

[[nodiscard]]
TokenKind LookupKeyword(std::string_view word) noexcept;

} // namespace Moshiro

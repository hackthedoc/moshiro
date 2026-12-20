#pragma once

#include "Moshiro/Driver/CommandLineOptions.hpp"

#include <expected>
#include <span>
#include <string>
#include <string_view>

namespace Moshiro {

[[nodiscard]]
std::expected<CommandLineOptions, std::string> ParseCommandLine(std::span<const std::string_view> arguments);

} // namespace Moshiro

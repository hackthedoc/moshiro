#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace Moshiro {

enum class CompilerAction : std::uint8_t {
    Check,
    Help,
    Version,
};

enum class ColorPreference : std::uint8_t {
    Auto,
    Always,
    Never,
};

struct CommandLineOptions {
    CompilerAction action = CompilerAction::Check;
    ColorPreference color = ColorPreference::Auto;

    std::size_t errorLimit = 20;

    std::vector<std::filesystem::path> inputFiles;
};

} // namespace Moshiro

#include "Moshiro/Driver/CommandLineParser.hpp"

#include "Moshiro/Driver/CommandLineOptions.hpp"

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>

namespace Moshiro {

namespace {

[[nodiscard]]
std::expected<ColorPreference, std::string> ParseColorPreference(std::string_view value) {
    if (value == "auto") {
        return ColorPreference::Auto;
    }

    if (value == "always") {
        return ColorPreference::Always;
    }

    if (value == "never") {
        return ColorPreference::Never;
    }

    return std::unexpected(
        std::format("invalid color preference '{}', expected 'auto', 'always' or 'never'", value));
}

[[nodiscard]]
std::expected<std::size_t, std::string> ParseErrorLimit(std::string_view value) {
    std::size_t limit = 0;

    const auto* begin = value.data();
    const auto* end = begin + value.size();
    const auto [ptr, error] = std::from_chars(begin, end, limit);

    if (error != std::errc{} || ptr != end) {
        return std::unexpected(std::format("invalid error limit '{}', expected a non-negative integer", value));
    }

    return limit;
}

} // namespace

[[nodiscard]]
std::expected<CommandLineOptions, std::string> ParseCommandLine(std::span<const std::string_view> arguments) {
    CommandLineOptions options;
    bool parseOptions = true;

    for (const auto argument : arguments) {
        if (argument.empty()) {
            return std::unexpected("empty command-line argument");
        }

        if (!parseOptions) {
            options.inputFiles.emplace_back(argument);
            continue;
        }

        if (argument == "--") {
            parseOptions = false;
            continue;
        }

        if (argument == "--help" || argument == "-h") {
            options.action = CompilerAction::Help;
            continue;
        }

        if (argument == "--version" || argument == "-v") {
            if (options.action != CompilerAction::Help) {
                options.action = CompilerAction::Version;
            }

            continue;
        }

        if (argument == "--check") {
            continue;
        }

        constexpr std::string_view ColorPrefix = "--color=";

        if (argument.starts_with(ColorPrefix)) {
            const auto value = argument.substr(ColorPrefix.size());
            const auto color = ParseColorPreference(value);

            if (!color) {
                return std::unexpected(color.error());
            }

            options.color = *color;

            continue;
        }

        constexpr std::string_view ErrorLimitPrefix = "--error-limit=";

        if (argument.starts_with(ErrorLimitPrefix)) {
            const auto value = argument.substr(ErrorLimitPrefix.size());
            const auto limit = ParseErrorLimit(value);

            if (!limit) {
                return std::unexpected(limit.error());
            }

            options.errorLimit = *limit;

            continue;
        }

        if (argument.starts_with('-')) {
            return std::unexpected(std::format("unknown options '{}'", argument));
        }

        options.inputFiles.emplace_back(argument);
    }

    if (options.action == CompilerAction::Check && options.inputFiles.empty()) {
        return std::unexpected("no input files");
    }

    return options;
}

} // namespace Moshiro

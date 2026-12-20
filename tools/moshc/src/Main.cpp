#include <Moshiro/Basic/Version.hpp>
#include "Moshiro/Driver/CommandLineParser.hpp"
#include "Moshiro/Driver/CompilerDriver.hpp"

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>
#include <vector>

int main(int argc, char** argv) {
    try {
        std::vector<std::string_view> arguments;

        if (argc > 1) {
            arguments.reserve(static_cast<std::size_t>(argc - 1));
        }

        for (int i = 1; i < argc; i++) {
            arguments.emplace_back(argv[i]);
        }

        const auto options = Moshiro::ParseCommandLine(arguments);

        if (!options) {
            std::cerr << "moshc: error: " << options.error() << '\n'
                      << "Try 'moshc --help' for more informations.\n";

            return EXIT_FAILURE;
        }

        Moshiro::CompilerDriver driver{std::cout, std::cerr};

        return driver.Run(*options);
    } catch (const std::exception& exception) {
        std::cerr << "moshc: internal compiler error: " << exception.what() << '\n';

        return EXIT_FAILURE;
    } catch (...) {
        std::cerr << "moshc: internal compiler error: unknown exception\n";

        return EXIT_FAILURE;
    }
}

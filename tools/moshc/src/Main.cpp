#include <Moshiro/Basic/Version.hpp>

#include <cstdlib>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view{argv[1]} == "--version") {
        std::cout << "Moshiro Compiler "
                  << Moshiro::getVersion()
                  << '\n';

        return EXIT_SUCCESS;
    }

    std::cerr << "Usage: moshc --version\n";

    return EXIT_FAILURE;
}

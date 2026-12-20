#pragma once

#include "Moshiro/Driver/CommandLineOptions.hpp"

#include <iosfwd>

namespace Moshiro {

class CompilerDriver {
public:
    CompilerDriver(std::ostream& output, std::ostream& errors) noexcept;

    [[nodiscard]]
    int Run(const CommandLineOptions& options);

private:
    void PrintHelp() const;
    void PrintVersion() const;

    [[nodiscard]]
    int Check(const CommandLineOptions& options);

private:
    std::ostream& output;
    std::ostream& errors;
};

} // namespace Moshiro

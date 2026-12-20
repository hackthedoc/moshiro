#pragma once

#include <cstddef>

namespace Moshiro {

struct DiagnosticOptions {
    std::size_t errorLimit = 20; // 0 = unlimited errors
};

} // namespace Moshiro

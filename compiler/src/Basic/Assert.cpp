#include "Moshiro/Basic/Assert.hpp"

#include <cstdio>
#include <cstdlib>

namespace Moshiro::Detail {

[[noreturn]]
void ReportFatal(const char* reason, std::source_location where, std::string_view message) noexcept {
    std::fprintf(
        stderr,
        "moshc: %s\n  at %s:%lu in %s\n",
        reason,
        where.file_name(),
        static_cast<unsigned long>(where.line()),
        where.function_name()
    );

    if (!message.empty()) {
        std::fwrite(message.data(), 1, message.size(), stderr);
        std::fputc('\n', stderr);
    }

    std::fflush(stderr);
    std::abort();
}

} // namespace Moshiro::Detail

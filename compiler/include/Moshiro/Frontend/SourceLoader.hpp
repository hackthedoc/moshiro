#pragma once

#include "Moshiro/Basic/FileID.hpp"
#include "Moshiro/Basic/SourceManager.hpp"

#include <filesystem>
#include <optional>
#include <string_view>

namespace Moshiro {

class DiagnosticEngine;

class SourceLoader {
public:
    SourceLoader(SourceManager& sources, DiagnosticEngine& diagnostics) noexcept;

    [[nodiscard]]
    std::optional<FileID> LoadFile(const std::filesystem::path& path);

    [[nodiscard]]
    std::optional<FileID> LoadMemory(const std::string& name, std::string content);

private:
    [[nodiscard]]
    bool Validate(FileID file);

    void ReportLoadError(SourceManagerError error, std::string_view name);

private:
    SourceManager& sources;
    DiagnosticEngine& diagnostics;
};

} // namespace Moshiro

#pragma once

#include "Moshiro/Basic/FileID.hpp"
#include "Moshiro/Basic/LineTable.hpp"
#include "Moshiro/Basic/SourceBuffer.hpp"
#include "Moshiro/Basic/SourceLocation.hpp"
#include "Moshiro/Basic/SourcePosition.hpp"
#include "Moshiro/Basic/SourceRange.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <expected>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>


namespace Moshiro {

enum class SourceManagerError : std::uint8_t {
    OpenFailed,
    SizeQueryFailed,
    FileTooLarge,
    ReadFailed,
    TooManyFiles,
};

class SourceManager {
public:
    SourceManager() = default;
    ~SourceManager() = default;

    SourceManager(const SourceManager&) = delete;
    SourceManager& operator=(const SourceManager&) = delete;

    SourceManager(SourceManager&&) = delete;
    SourceManager& operator=(SourceManager&&) = delete;

    [[nodiscard]]
    std::expected<FileID, SourceManagerError> LoadFile(const std::filesystem::path& path);

    [[nodiscard]]
    std::expected<FileID, SourceManagerError> AddBuffer(std::string name, std::string content);

    [[nodiscard]]
    const SourceBuffer* GetBuffer(FileID file) const noexcept;

    [[nodiscard]]
    std::optional<std::string_view> GetName(FileID file) const noexcept;

    [[nodiscard]]
    std::optional<std::string_view> GetText(FileID file) const noexcept;

    [[nodiscard]]
    std::optional<std::string_view> GetText(SourceRange range) const noexcept;

    [[nodiscard]]
    std::optional<SourcePosition> GetPosition(SourceLocation location) const;

    [[nodiscard]]
    std::optional<std::string_view> GetLineText(FileID file, std::uint64_t line) const;

    [[nodiscard]]
    bool IsValid(FileID file) const noexcept;

    [[nodiscard]]
    bool IsValid(SourceLocation location) const noexcept;

    [[nodiscard]]
    bool IsValid(SourceRange range) const noexcept;

    [[nodiscard]]
    std::size_t GetFileCount() const noexcept {
        return files.size();
    }

private:
    struct SourceEntry {
        std::string name;
        SourceBuffer buffer;

        mutable std::optional<LineTable> lineTable = std::nullopt;
    };

    [[nodiscard]]
    std::expected<FileID, SourceManagerError> RegisterBuffer(std::string name, SourceBuffer buffer);

    [[nodiscard]]
    const SourceEntry* GetEntry(FileID file) const noexcept;

    [[nodiscard]]
    const LineTable& GetLineTable(const SourceEntry& entry) const;

private:
    std::deque<SourceEntry> files;
};

} // namespace Moshiro

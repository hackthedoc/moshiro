#include "Moshiro/Basic/SourceManager.hpp"

#include "Moshiro/Basic/Assert.hpp"

#include <expected>
#include <limits>
#include <optional>
#include <string_view>
#include <utility>


namespace Moshiro {
namespace {

[[nodiscard]]
constexpr SourceManagerError ConvertError(SourceBufferError error) noexcept {
    switch (error) {
    case SourceBufferError::OpenFailed:
        return SourceManagerError::OpenFailed;

    case SourceBufferError::SizeQueryFailed:
        return SourceManagerError::SizeQueryFailed;

    case SourceBufferError::FileTooLarge:
        return SourceManagerError::FileTooLarge;

    case SourceBufferError::ReadFailed:
        return SourceManagerError::ReadFailed;
    }

    MOSHIRO_UNREACHABLE("Unknown SourceBufferError value {}", static_cast<unsigned>(error));
}

} // namespace

std::expected<FileID, SourceManagerError> SourceManager::LoadFile(
    const std::filesystem::path& path) {
    auto buffer = SourceBuffer::FromFile(path);
    if (!buffer) {
        return std::unexpected(ConvertError(buffer.error()));
    }
    return RegisterBuffer(path.string(), std::move(*buffer));
}

std::expected<FileID, SourceManagerError> SourceManager::AddBuffer(
    std::string name, std::string content) {
    auto buffer = SourceBuffer::FromMemory(std::move(content));
    if (!buffer) {
        return std::unexpected(ConvertError(buffer.error()));
    }
    return RegisterBuffer(std::move(name), std::move(*buffer));
}

std::expected<FileID, SourceManagerError> SourceManager::RegisterBuffer(
    std::string name, SourceBuffer buffer) {
    if (files.size() >= std::numeric_limits<std::uint32_t>::max()) {
        return std::unexpected(SourceManagerError::TooManyFiles);
    }

    files.push_back(SourceEntry{std::move(name), std::move(buffer)});

    return FileID{static_cast<std::uint32_t>(files.size())};
}

const SourceManager::SourceEntry* SourceManager::GetEntry(FileID file) const noexcept {
    if (!IsValid(file)) {
        return nullptr;
    }

    return &files[file.GetValue() - 1];
}

const SourceBuffer* SourceManager::GetBuffer(FileID file) const noexcept {
    const SourceEntry* entry = GetEntry(file);

    if (!entry) {
        return nullptr;
    }

    return &entry->buffer;
}

std::optional<std::string_view> SourceManager::GetName(FileID file) const noexcept {
    const SourceEntry* entry = GetEntry(file);

    if (!entry) {
        return std::nullopt;
    }

    return std::string_view{entry->name};
}

std::optional<std::string_view> SourceManager::GetText(FileID file) const noexcept {
    const SourceBuffer* buffer = GetBuffer(file);

    if (!buffer) {
        return std::nullopt;
    }

    return buffer->GetText();
}

std::optional<std::string_view> SourceManager::GetText(SourceRange range) const noexcept {
    const SourceBuffer* buffer = GetBuffer(range.GetFileID());

    if (!buffer || !range.IsValid()) {
        return std::nullopt;
    }

    if (range.GetEnd().GetOffset() > buffer->GetSize()) {
        return std::nullopt;
    }

    return buffer->GetText().substr(range.GetBegin().GetOffset(), range.GetLength());
}

const LineTable& SourceManager::GetLineTable(const SourceEntry& entry) const {
    if (!entry.lineTable) {
        entry.lineTable.emplace(entry.buffer);
    }

    return *entry.lineTable;
}

std::optional<SourcePosition> SourceManager::GetPosition(SourceLocation location) const {
    const SourceEntry* entry = GetEntry(location.GetFileID());

    if (!entry) {
        return std::nullopt;
    }

    return GetLineTable(*entry).GetPosition(location.GetOffset());
}

std::optional<std::string_view> SourceManager::GetLineText(FileID file, std::uint64_t line) const {
    const SourceEntry* entry = GetEntry(file);

    if (!entry) {
        return std::nullopt;
    }

    const auto& table = GetLineTable(*entry);
    const auto begin = table.GetLineStart(line);

    if (!begin) {
        return std::nullopt;
    }

    const auto next = table.GetLineStart(line + 1);
    const auto end = next.value_or(entry->buffer.GetSize());

    auto text = entry->buffer.GetText().substr(*begin, end - *begin);

    if (text.ends_with('\n')) {
        text.remove_suffix(1);

        if (text.ends_with('\r')) {
            text.remove_suffix(1);
        }
    }

    return text;
}

bool SourceManager::IsValid(FileID file) const noexcept {
    return file.IsValid() && file.GetValue() <= files.size();
}

bool SourceManager::IsValid(SourceLocation location) const noexcept {
    const SourceBuffer* buffer = GetBuffer(location.GetFileID());

    if (!buffer) {
        return false;
    }

    return location.GetOffset() <= buffer->GetSize();
}

bool SourceManager::IsValid(SourceRange range) const noexcept {
    return range.IsValid() && IsValid(range.GetEnd());
}

} // namespace Moshiro

#include "Moshiro/Basic/SourceBuffer.hpp"

#include <fstream>
#include <limits>
#include <utility>

namespace Moshiro {

SourceBuffer::SourceBuffer(std::string content) noexcept : content(std::move(content)) {}

std::expected<SourceBuffer, SourceBufferError> SourceBuffer::FromFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);

    if (!file) {
        return std::unexpected(SourceBufferError::OpenFailed);
    }

    const auto end = file.tellg();

    if (end < 0) {
        return std::unexpected(SourceBufferError::SizeQueryFailed);
    }

    const std::uintmax_t size = static_cast<std::uintmax_t>(static_cast<std::streamoff>(end));

    if (size > MaxSize || size > std::numeric_limits<std::streamsize>::max()) {
        return std::unexpected(SourceBufferError::FileTooLarge);
    }

    file.seekg(0, std::ios::beg);

    if (!file) {
        return std::unexpected(SourceBufferError::ReadFailed);
    }

    std::string content;
    content.resize(static_cast<std::size_t>(size));

    if (!content.empty()) {
        file.read(content.data(), static_cast<std::streamsize>(size));

        if (!file) {
            return std::unexpected(SourceBufferError::ReadFailed);
        }
    }

    return SourceBuffer{std::move(content)};
}

std::expected<SourceBuffer, SourceBufferError> SourceBuffer::FromMemory(std::string content) {
    if (content.size() > MaxSize) {
        return std::unexpected(SourceBufferError::FileTooLarge);
    }

    return SourceBuffer{std::move(content)};
}

} // namespace Moshiro

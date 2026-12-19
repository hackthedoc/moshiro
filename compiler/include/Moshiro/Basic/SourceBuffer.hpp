#pragma once

#include <cstdint>
#include <expected>
#include <filesystem>
#include <limits>
#include <string>
#include <string_view>

namespace Moshiro {

enum class SourceBufferError : std::uint8_t {
    OpenFailed,
    SizeQueryFailed,
    FileTooLarge,
    ReadFailed,
};

class SourceBuffer {
public:
    SourceBuffer(const SourceBuffer&) = delete;
    SourceBuffer& operator=(const SourceBuffer&) = delete;

    SourceBuffer(SourceBuffer&&) noexcept = default;
    SourceBuffer& operator=(SourceBuffer&&) = delete;

    ~SourceBuffer() = default;

    [[nodiscard]]
    static std::expected<SourceBuffer, SourceBufferError> FromFile(
        const std::filesystem::path& path);

    [[nodiscard]]
    static std::expected<SourceBuffer, SourceBufferError> FromMemory(std::string content);

    [[nodiscard]]
    std::string_view GetText() const& noexcept {
        return content;
    }

    std::string_view GetText() const&& = delete;

    [[nodiscard]]
    const char* GetData() const& noexcept {
        return content.data();
    }

    const char* GetData() const&& = delete;

    [[nodiscard]]
    std::uint32_t GetSize() const noexcept {
        return static_cast<std::uint32_t>(content.size());
    }

    [[nodiscard]]
    bool IsEmpty() const noexcept {
        return content.empty();
    }

public:
    static constexpr std::uint32_t MaxSize = std::numeric_limits<std::uint32_t>::max();

private:
    explicit SourceBuffer(std::string content) noexcept;

private:
    std::string content;
};

} // namespace Moshiro

#include "Moshiro/Frontend/SourceLoader.hpp"

#include "Moshiro/Basic/Assert.hpp"
#include "Moshiro/Basic/FileID.hpp"
#include "Moshiro/Basic/SourceLocation.hpp"
#include "Moshiro/Basic/SourceManager.hpp"
#include "Moshiro/Basic/SourceRange.hpp"
#include "Moshiro/Basic/UTF8.hpp"
#include "Moshiro/Diagnostics/DiagnosticEngine.hpp"
#include "Moshiro/Diagnostics/DiagnosticID.hpp"
#include "Moshiro/Diagnostics/DiagnosticInfo.hpp"
#include <cstddef>
#include <optional>
#include <string_view>
#include <utility>

namespace Moshiro {

namespace {

[[nodiscard]]
constexpr DiagnosticID GetLoadDiagnostic(SourceManagerError error) noexcept {
    switch (error) {
    case SourceManagerError::OpenFailed:
        return DiagnosticID::FileOpenFailed;

    case SourceManagerError::ReadFailed:
        return DiagnosticID::FileReadFailed;

    case SourceManagerError::FileTooLarge:
        return DiagnosticID::FileTooLarge;

    case SourceManagerError::SizeQueryFailed:
        return DiagnosticID::FileSizeQueryFailed;

    case SourceManagerError::TooManyFiles:
        return DiagnosticID::TooManyErrors;
    }

    MOSHIRO_UNREACHABLE("Unknown source manager error");
}

[[nodiscard]]
constexpr std::string_view GetUTF8ErrorDescription(UTF8::Error error) noexcept {
    switch (error) {
        case UTF8::Error::UnexpectedEnd:
            return "incomplete UTF-8 sequence";

        case UTF8::Error::InvalidLead:
            return "invalid leading byte";

        case UTF8::Error::InvalidContinuation:
            return "invalid continuation byte";

        case UTF8::Error::Overlong:
            return "overlong UTF-8 encoding";

        case UTF8::Error::InvalidScalar:
            return "invalid Unicode scalar value";
    }

    MOSHIRO_UNREACHABLE("Unknown UTF-8 decoding error");
}

} // namespace

SourceLoader::SourceLoader(SourceManager& sources, DiagnosticEngine& diagnostics) noexcept
    : sources(sources)
    , diagnostics(diagnostics)
    {}

std::optional<FileID> SourceLoader::LoadFile(const std::filesystem::path& path) {
    if (diagnostics.HasFatalError()) {
        return std::nullopt;
    }

    auto result = sources.LoadFile(path);

    if (!result) {
        ReportLoadError(result.error(), path.string());
        return std::nullopt;
    }

    if (!Validate(*result)) {
        return std::nullopt;
    }

    return *result;
}

std::optional<FileID> SourceLoader::LoadMemory(const std::string& name, std::string content) {
    if (diagnostics.HasFatalError()) {
        return std::nullopt;
    }

    auto result = sources.AddBuffer(name, std::move(content));

    if (!result) {
        ReportLoadError(result.error(), name);
        return std::nullopt;
    }

    if (!Validate(*result)) {
        return std::nullopt;
    }

    return *result;
}

bool SourceLoader::Validate(FileID file) {
    const auto source = sources.GetText(file);

    if (!source) {
        MOSHIRO_UNREACHABLE("Cannot validate unregistered source file {}", file.GetValue());
    }

    constexpr std::size_t BOMSize = UTF8::BOM.size();

    const auto text = *source;

    std::size_t offset = 0;
    bool valid = true;

    if (UTF8::HasBOM(text)) {
        offset = BOMSize;

        if (UTF8::HasBOM(text.substr(offset))) {
            const SourceLocation location{file, static_cast<std::uint32_t>(offset)};

            diagnostics.Report(DiagnosticID::InvalidByteOrderMark, location)
                       .Primary(SourceRange{location, BOMSize}, "duplicate byte order mark")
                       .Help("Remove the additional byte order mark")
                       .Emit();

            return false;
        }
    }

    while (offset < text.size()) {
        if (diagnostics.HasFatalError()) {
            return false;
        }

        const auto remaining = text.substr(offset);

        if (remaining.front() == '\0') {
            const SourceLocation location{file, static_cast<std::uint32_t>(offset)};

            diagnostics.Report(DiagnosticID::NullCharacterInSource, location)
                       .Primary(SourceRange{location, 1}, "unexpectexd null character")
                       .Help("Remove the null character or use an escape sequence in a compatible literal")
                       .Emit();

            valid = false;
            offset++;

            continue;

        }

        if (remaining.front() == '\r') {
            if (remaining.starts_with("\r\n")) {
                offset += 2;
                continue;
            }

            const SourceLocation location{file, static_cast<std::uint32_t>(offset)};

            diagnostics.Report(DiagnosticID::InvalidLineEnding, location)
                       .Primary(SourceRange{location, 1}, "standalone carriage return")
                       .Help("Use LF or CRLF line endings")
                       .Emit();

            valid = false;
            offset++;

            continue;
        }

        const auto decoded = UTF8::Decode(remaining);

        if (!decoded) {
            const SourceLocation location{file, static_cast<std::uint32_t>(offset)};

            diagnostics.Report(DiagnosticID::InvalidUTF8, location)
                       .Primary(SourceRange{location, 1}, "{}", GetUTF8ErrorDescription(decoded.error()))
                       .Help("Save the source file using UTF-8 encoding")
                       .Emit();

            return false;
        }

        offset += decoded->width;
    }

    return valid;
}

void SourceLoader::ReportLoadError(SourceManagerError error, std::string_view name) {
    const auto id = GetLoadDiagnostic(error);
    const auto info = GetDiagnosticInfo(id);

    diagnostics.Report(id)
               .Message("{} '{}'", info.message, name)
               .Emit();
}

} // namespace Moshiro

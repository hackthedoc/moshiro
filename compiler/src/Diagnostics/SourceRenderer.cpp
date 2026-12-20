#include "Moshiro/Diagnostics/SourceRenderer.hpp"

#include "Moshiro/Basic/SourceManager.hpp"
#include "Moshiro/Diagnostics/Diagnostic.hpp"
#include "Moshiro/Diagnostics/TerminalColor.hpp"

#include <algorithm>
#include <cstdint>
#include <string_view>

namespace Moshiro {

namespace {

constexpr std::size_t TabWidth = 4;

constexpr std::uint64_t ContextLineCount = 3;

enum class AnnotationKind : std::uint8_t {
    Primary,
    Secondary,
};

struct Annotation {
    FileID file;

    std::uint64_t line;
    std::uint64_t column;

    std::uint32_t length;

    AnnotationKind kind;

    std::string_view message;
    std::string_view color{};
};

void AppendSource(std::string& output, std::string_view bytes) {
    for (unsigned char byte : bytes) {
        if (byte == '\t') {
            output.append(TabWidth - output.size() % TabWidth, ' ');
        } else if (byte >= 0x20u && byte <= 0x7Eu) {
            output.push_back(static_cast<char>(byte));
        } else {
            output += std::format("\\x{:02X}", byte);
        }
    }
}

void CollectAnnotation(std::vector<Annotation>& annotations, const SourceManager& sources, const DiagnosticLabel& label, AnnotationKind kind) {
    const auto range = label.range;

    if (!sources.IsValid(range)) {
        return;
    }

    const auto begin = sources.GetPosition(range.GetBegin());
    const auto end = sources.GetPosition(range.GetEnd());

    if (!begin || !end) {
        return;
    }

    const auto file = range.GetFileID();

    auto lastLine = end->line;

    if (lastLine > begin->line && end->column == 1) {
        lastLine--;
    }

    for (auto line = begin->line; line <= lastLine; line++) {
        if (line - begin->line == ContextLineCount && lastLine - line >= ContextLineCount) {
            line = lastLine - ContextLineCount + 1;
        }

        const auto text = sources.GetLineText(file, line);

        if (!text) {
            continue;
        }

        const auto lineLength = static_cast<std::uint64_t>(text->size());

        const auto start = line == begin->line
            ? std::min(begin->column - 1, lineLength)
            : 0;

        const auto finish = line == end->line
            ? std::min(end->column - 1, lineLength)
            : lineLength;

        annotations.push_back(Annotation{
            file,
            line,
            start + 1,
            static_cast<std::uint32_t>(finish - start),
            kind,
            line == lastLine
                ? std::string_view{label.message}
                : std::string_view{}
        });
    }
}

[[nodiscard]]
std::vector<Annotation> CollectAnnotations(const SourceManager& sources, const Diagnostic& diagnostic) {
    std::vector<Annotation> annotations;

    const auto& primary = diagnostic.GetPrimaryLabel();
    const auto secondary = diagnostic.GetSecondaryLabels();

    annotations.reserve(secondary.size() + (primary ? 1 : 0));

    if (primary) {
        CollectAnnotation(annotations, sources, *primary, AnnotationKind::Primary);
    }

    for (const auto& label : secondary) {
        CollectAnnotation(annotations, sources, label, AnnotationKind::Secondary);
    }

    return annotations;
}

void SortAnnotations(std::vector<Annotation>& annotations, FileID mainFile) {
    const auto key = [mainFile](const Annotation& annotation) {
        return std::tuple{
            annotation.file != mainFile,
            annotation.file.GetValue(),
            annotation.line,
            annotation.column,
            annotation.kind
        };
    };

    std::stable_sort(annotations.begin(), annotations.end(), [&key](const Annotation& first, const Annotation& second) {
        return key(first) < key(second);
    });
}

void RenderMarker(std::ostream& output, std::string_view line, const Annotation& annotation, std::string_view gutter) {
    const auto start = static_cast<size_t>(annotation.column - 1);

    const auto length = annotation.length;

    if (start > line.size() || length > line.size() - start) {
        return;
    }

    std::string expanded;

    AppendSource(expanded, line.substr(0, start));

    const auto left = expanded.size();

    AppendSource(expanded, line.substr(start, length));

    const auto width = expanded.size() - left;

    output << gutter << "| " << std::string(left, ' ') << annotation.color;

    switch (annotation.kind) {
    case AnnotationKind::Primary: {
        output << '^';

        if (width > 1) {
            output << std::string(width - 1, '~');
        }
    } break;
    case AnnotationKind::Secondary: {
        output << std::string(std::max<std::size_t>(width, 1), '-');
    } break;
    }

    if (!annotation.message.empty()) {
        output << ' ' << annotation.message;
    }

    if (!annotation.color.empty()) {
        output << ansi::Reset;
    }

    output << '\n';
}

void RenderAnnotatedLine(std::ostream& output, std::string_view line, std::uint64_t lineNumber, std::span<const Annotation> annotations, std::size_t gutterWidth) {
    std::string expanded;
    expanded.reserve(line.size());

    AppendSource(expanded, line);

    const auto number = std::to_string(lineNumber);

    const std::string padding(gutterWidth - number.size(), ' ');

    const std::string gutter(gutterWidth + 2, ' ');

    output << ' ' << padding << number << " | " << expanded << '\n';

    for (const auto& annotation: annotations) {
        RenderMarker(output, line, annotation, gutter);
    }

    output << gutter << "|\n";
}

void RenderAnnotatedFile(std::ostream& output, const SourceManager& sources, std::span<const Annotation> annotations, bool showFileHeader) {
    if (annotations.empty()) {
        return;
    }

    const auto& first = annotations.front();
    const auto file = first.file;

    if (showFileHeader) {
        const auto name = sources.GetName(file);

        if (name) {
            output << std::format("  ::: {}:{}:{}\n", *name, first.line, first.column);
        }
    }

    const auto gutterWidth = std::to_string(annotations.back().line).size();

    const std::string gutter(gutterWidth + 2, ' ');

    output << gutter << "|\n";

    std::uint64_t previousLine = 0;
    std::size_t begin = 0;

    while (begin < annotations.size()) {
        const auto lineNumber = annotations[begin].line;

        std::size_t end = begin + 1;

        while (end < annotations.size() && annotations[end].line == lineNumber) {
            end++;
        }

        if (previousLine != 0 && lineNumber > previousLine + 1) {
            const auto omitted = lineNumber - previousLine - 1;

            output << std::format("{}... {} {} omitted\n", gutter, omitted, omitted == 1 ? "line" : "lines");

            output << gutter << "|\n";
        }

        const auto line = sources.GetLineText(file, lineNumber);

        if (line) {
            RenderAnnotatedLine(output, *line, lineNumber, annotations.subspan(begin, end - begin), gutterWidth);
        }

        previousLine = lineNumber;
        begin = end;
    }
}

} // namespace


SourceRenderer::SourceRenderer(const SourceManager& sources, std::ostream& output, ColorMode colorMode) noexcept
    : sources(sources)
    , output(output)
    , colorMode(colorMode)
    {}

void SourceRenderer::Render(const Diagnostic& diagnostic) const {
    auto annotations = CollectAnnotations(sources, diagnostic);

    if (annotations.empty()) {
        return;
    }

    if (colorMode == ColorMode::Always)  {
        const auto primaryColor = ansi::GetColor(diagnostic.GetSeverity());

        for (auto& annotation : annotations) {
            annotation.color = annotation.kind == AnnotationKind::Primary
                ? primaryColor
                : ansi::Cyan;
        }
    }

    const auto location = diagnostic.GetLocation();

    const auto mainFile = sources.IsValid(location)
        ? location.GetFileID()
        : FileID{};

    SortAnnotations(annotations, mainFile);

    const std::span<const Annotation> view{annotations};

    std::size_t begin = 0;

    while (begin < view.size()) {
        const auto file = view[begin].file;

        std::size_t end = begin + 1;

        while (end < view.size() && view[end].file == file) {
            end++;
        }

        RenderAnnotatedFile(output, sources, view.subspan(begin, end-begin), file != mainFile);

        begin = end;
    }
}

} // namespace Moshiro

#include <Moshiro/Basic/SourceManager.hpp>
#include <Moshiro/Diagnostics/DiagnosticBuilder.hpp>
#include <Moshiro/Diagnostics/DiagnosticEngine.hpp>
#include <Moshiro/Diagnostics/DiagnosticInfo.hpp>

#include <doctest/doctest.h>
#include <string>
#include <type_traits>
#include <utility>

namespace Moshiro {

TEST_SUITE("Diagnostics.DiagnosticBuilder") {
    TEST_CASE("Builder preserves default diagnostic metadata") {
        auto diagnostic = DiagnosticBuilder{DiagnosticID::InvalidUTF8}.Build();

        const auto info = GetDiagnosticInfo(DiagnosticID::InvalidUTF8);

        CHECK(diagnostic.GetID() == info.id);
        CHECK(diagnostic.GetSeverity() == info.severity);
        CHECK(diagnostic.GetMessage() == info.message);
    }

    TEST_CASE("Builder supports custom messages") {
        auto diagnostic = DiagnosticBuilder{DiagnosticID::FileOpenFailed}
                              .Message("Unable to open '{}'", "main.mosh")
                              .Build();

        CHECK(diagnostic.GetMessage() == "Unable to open 'main.mosh'");
    }

    TEST_CASE("Builder supports multiple formatting arguments") {
        auto diagnostic = DiagnosticBuilder{DiagnosticID::UnexpectedCharacter}
                              .Message("Expected '{}', found '{}'", 'a', 'b')
                              .Build();

        CHECK(diagnostic.GetMessage() == "Expected 'a', found 'b'");
    }

    TEST_CASE("Builder preserves source location") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceLocation location{*file, 2};

        auto diagnostic = DiagnosticBuilder{DiagnosticID::UnexpectedCharacter, location}.Build();

        CHECK(diagnostic.GetLocation() == location);
    }

    TEST_CASE("Builder supports primary labels without messages") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 0}, 5};

        auto diagnostic =
            DiagnosticBuilder{DiagnosticID::UnexpectedCharacter}.Primary(range).Build();

        const auto& label = diagnostic.GetPrimaryLabel();

        REQUIRE(label.has_value());

        CHECK(label->range == range);
        CHECK(label->message.empty());
    }

    TEST_CASE("Builder formats primary labels") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "0b102");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 4}, 1};

        auto diagnostic = DiagnosticBuilder{DiagnosticID::InvalidBinaryDigit}
                              .Primary(range, "invalid digit '{}'", '2')
                              .Build();

        const auto& label = diagnostic.GetPrimaryLabel();

        REQUIRE(label.has_value());

        CHECK(label->range == range);
        CHECK(label->message == "invalid digit '2'");
    }

    TEST_CASE("Builder supports multiple secondary labels") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello World");

        REQUIRE(file.has_value());

        SourceRange first{SourceLocation{*file, 0}, 5};
        SourceRange second{SourceLocation{*file, 6}, 5};

        auto diagnostic = DiagnosticBuilder{DiagnosticID::UnexpectedCharacter}
                              .Secondary(first, "First")
                              .Secondary(second, "Second")
                              .Build();

        const auto labels = diagnostic.GetSecondaryLabels();

        REQUIRE(labels.size() == 2);

        CHECK(labels[0].range == first);
        CHECK(labels[0].message == "First");

        CHECK(labels[1].range == second);
        CHECK(labels[1].message == "Second");
    }

    TEST_CASE("Builder supports formatted notes and help") {
        auto diagnostic = DiagnosticBuilder{DiagnosticID::InvalidBinaryDigit}
                              .Note("Expected base {}", 2)
                              .Help("Use '{}' or '{}'", '0', '1')
                              .Build();

        const auto remarks = diagnostic.GetRemarks();

        REQUIRE(remarks.size() == 2);

        CHECK(remarks[0].kind == DiagnosticRemarkKind::Note);
        CHECK(remarks[0].message == "Expected base 2");

        CHECK(remarks[1].kind == DiagnosticRemarkKind::Help);
        CHECK(remarks[1].message == "Use '0' or '1'");
    }

    TEST_CASE("Builder supports conditional construction") {
        DiagnosticBuilder builder{DiagnosticID::InvalidUTF8};

        builder.Note("Invalid encoding");
        builder.Help("Save the file as UTF-8");

        auto diagnostic = builder.Build();

        CHECK(diagnostic.GetRemarks().size() == 2);
    }

    TEST_CASE("Moving a builder preserves its diagnostic") {
        DiagnosticBuilder original{DiagnosticID::InvalidUTF8};

        original.Note("Original note");

        auto moved = std::move(original);
        auto diagnostic = moved.Build();

        REQUIRE(diagnostic.GetRemarks().size() == 1);

        CHECK(diagnostic.GetRemarks()[0].message == "Original note");
    }

    TEST_CASE("Formatted messages own their contents") {
        DiagnosticBuilder builder{DiagnosticID::FileOpenFailed};

        std::string filename = "main.mosh";

        builder.Message("Cannot open {}", filename);

        filename = "modified.mosh";

        auto diagnostic = builder.Build();

        CHECK(diagnostic.GetMessage() == "Cannot open main.mosh");
    }
    TEST_CASE("Building consumes a diagnostic builder") {
        DiagnosticBuilder builder{DiagnosticID::InvalidUTF8};

        REQUIRE(builder.IsActive());

        auto diagnostic = builder.Build();

        CHECK_FALSE(builder.IsActive());
        CHECK(diagnostic.GetID() == DiagnosticID::InvalidUTF8);
    }

    TEST_CASE("Emission consumes a diagnostic builder") {
        DiagnosticEngine engine;

        auto builder = engine.Report(DiagnosticID::InvalidUTF8);

        REQUIRE(builder.IsActive());

        builder.Emit();

        CHECK_FALSE(builder.IsActive());
        CHECK(engine.GetDiagnosticCount() == 1);
    }

    TEST_CASE("Moving a builder deactivates the original") {
        DiagnosticEngine engine;

        auto original = engine.Report(DiagnosticID::InvalidUTF8);

        auto moved = std::move(original);

        CHECK_FALSE(original.IsActive());
        CHECK(moved.IsActive());

        moved.Emit();

        CHECK(engine.GetDiagnosticCount() == 1);
    }

    TEST_CASE("Building an engine diagnostic does not automatically emit it") {
        DiagnosticEngine engine;

        auto diagnostic = engine.Report(DiagnosticID::InvalidUTF8).Note("Invalid encoding").Build();

        CHECK(engine.GetDiagnosticCount() == 0);

        engine.Emit(std::move(diagnostic));

        CHECK(engine.GetDiagnosticCount() == 1);
    }

    TEST_CASE("Discarding an active builder does not emit a diagnostic") {
        DiagnosticEngine engine;

        {
            auto builder = engine.Report(DiagnosticID::InvalidUTF8);

            builder.Note("Discarded diagnostic");
        }

        CHECK(engine.GetDiagnosticCount() == 0);
    }
}

static_assert(!std::is_copy_constructible_v<DiagnosticBuilder>);
static_assert(!std::is_copy_assignable_v<DiagnosticBuilder>);
static_assert(std::is_nothrow_move_constructible_v<DiagnosticBuilder>);
static_assert(std::is_nothrow_move_assignable_v<DiagnosticBuilder>);

} // namespace Moshiro

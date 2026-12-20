#include <Moshiro/Basic/SourceManager.hpp>
#include <Moshiro/Diagnostics/Diagnostic.hpp>
#include <Moshiro/Diagnostics/DiagnosticInfo.hpp>

#include <doctest/doctest.h>
#include <string>
#include <type_traits>


namespace Moshiro {

TEST_SUITE("Diagnostics.Diagnostic") {
    TEST_CASE("Diagnostic inherits catalogue metadata") {
        Diagnostic diagnostic{DiagnosticID::InvalidUTF8};

        const auto info = GetDiagnosticInfo(DiagnosticID::InvalidUTF8);

        CHECK(diagnostic.GetID() == info.id);
        CHECK(diagnostic.GetSeverity() == info.severity);
        CHECK(diagnostic.GetMessage() == info.message);
    }

    TEST_CASE("Diagnostic can exist without a source location") {
        Diagnostic diagnostic{DiagnosticID::FileOpenFailed};

        CHECK_FALSE(diagnostic.HasLocation());
        CHECK_FALSE(diagnostic.GetLocation().IsValid());
    }

    TEST_CASE("New diagnostic contains no annotations") {
        Diagnostic diagnostic{DiagnosticID::InvalidUTF8};

        CHECK_FALSE(diagnostic.GetPrimaryLabel().has_value());
        CHECK(diagnostic.GetSecondaryLabels().empty());
        CHECK(diagnostic.GetRemarks().empty());
    }

    TEST_CASE("Diagnostic preserves its source location") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceLocation location{*file, 2};

        Diagnostic diagnostic{DiagnosticID::UnexpectedCharacter, location};

        CHECK(diagnostic.HasLocation());
        CHECK(diagnostic.GetLocation() == location);
    }

    TEST_CASE("Diagnostic message can be customized") {
        Diagnostic diagnostic{DiagnosticID::InvalidUTF8};

        diagnostic.SetMessage("Custom error message");

        CHECK(diagnostic.GetMessage() == "Custom error message");
    }

    TEST_CASE("Diagnostic owns its message") {
        Diagnostic diagnostic{DiagnosticID::InvalidUTF8};

        std::string message = "Original message";

        diagnostic.SetMessage(message);

        message = "Modified message";

        CHECK(diagnostic.GetMessage() == "Original message");
    }

    TEST_CASE("Primary label preserves its source range") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 1}, 3};

        Diagnostic diagnostic{DiagnosticID::UnexpectedCharacter};

        diagnostic.SetPrimaryLabel(range, "Invalid character");

        const auto& label = diagnostic.GetPrimaryLabel();

        REQUIRE(label.has_value());

        CHECK(label->range == range);
        CHECK(label->message == "Invalid character");
    }

    TEST_CASE("Primary label supplies a missing location") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange range{SourceLocation{*file, 2}, 1};

        Diagnostic diagnostic{DiagnosticID::UnexpectedCharacter};

        diagnostic.SetPrimaryLabel(range);

        CHECK(diagnostic.HasLocation());
        CHECK(diagnostic.GetLocation() == range.GetBegin());
    }

    TEST_CASE("Primary label preserves an explicit diagnostic location") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceLocation location{*file, 2};
        SourceRange range{SourceLocation{*file, 0}, 5};

        Diagnostic diagnostic{DiagnosticID::UnexpectedCharacter, location};

        diagnostic.SetPrimaryLabel(range);

        CHECK(diagnostic.GetLocation() == location);
    }

    TEST_CASE("Secondary labels preserve insertion order") {
        SourceManager sources;

        auto file = sources.AddBuffer("main.mosh", "Hello");

        REQUIRE(file.has_value());

        SourceRange first{SourceLocation{*file, 0}, 1};
        SourceRange second{SourceLocation{*file, 3}, 1};

        Diagnostic diagnostic{DiagnosticID::UnexpectedCharacter};

        diagnostic.AddSecondaryLabel(first, "First");
        diagnostic.AddSecondaryLabel(second, "Second");

        const auto labels = diagnostic.GetSecondaryLabels();

        REQUIRE(labels.size() == 2);

        CHECK(labels[0].range == first);
        CHECK(labels[0].message == "First");

        CHECK(labels[1].range == second);
        CHECK(labels[1].message == "Second");
    }

    TEST_CASE("Secondary labels can reference different source files") {
        SourceManager sources;

        auto first = sources.AddBuffer("first.mosh", "Hello");
        auto second = sources.AddBuffer("second.mosh", "World");

        REQUIRE(first.has_value());
        REQUIRE(second.has_value());

        Diagnostic diagnostic{DiagnosticID::UnexpectedCharacter, SourceLocation{*first, 0}};

        diagnostic.AddSecondaryLabel(SourceRange{SourceLocation{*second, 0}, 5});

        const auto labels = diagnostic.GetSecondaryLabels();

        REQUIRE(labels.size() == 1);

        CHECK(labels[0].range.GetFileID() == *second);
    }

    TEST_CASE("Notes and help preserve insertion order") {
        Diagnostic diagnostic{DiagnosticID::InvalidBinaryDigit};

        diagnostic.AddNote("First note");
        diagnostic.AddHelp("Suggested solution");
        diagnostic.AddNote("Second note");

        const auto remarks = diagnostic.GetRemarks();

        REQUIRE(remarks.size() == 3);

        CHECK(remarks[0].kind == DiagnosticRemarkKind::Note);
        CHECK(remarks[0].message == "First note");

        CHECK(remarks[1].kind == DiagnosticRemarkKind::Help);
        CHECK(remarks[1].message == "Suggested solution");

        CHECK(remarks[2].kind == DiagnosticRemarkKind::Note);
        CHECK(remarks[2].message == "Second note");
    }

    TEST_CASE("Error diagnostic reports its severity") {
        Diagnostic diagnostic{DiagnosticID::InvalidBinaryDigit};

        CHECK(diagnostic.IsError());
        CHECK_FALSE(diagnostic.IsFatal());
    }

    TEST_CASE("Fatal diagnostic is also an error") {
        Diagnostic diagnostic{DiagnosticID::TooManyErrors};

        CHECK(diagnostic.IsError());
        CHECK(diagnostic.IsFatal());
    }
}

static_assert(std::is_move_constructible_v<Diagnostic>);
static_assert(std::is_nothrow_move_constructible_v<Diagnostic>);
static_assert(std::is_copy_constructible_v<Diagnostic>);

} // namespace Moshiro

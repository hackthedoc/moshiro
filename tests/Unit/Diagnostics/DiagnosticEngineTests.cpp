#include <Moshiro/Basic/SourceManager.hpp>
#include <Moshiro/Diagnostics/DiagnosticEngine.hpp>

#include <doctest/doctest.h>
#include <type_traits>
#include <utility>


namespace Moshiro {

TEST_SUITE("Diagnostics.DiagnosticEngine") {
    TEST_CASE("New engine contains no diagnostics") {
        DiagnosticEngine engine;

        CHECK(engine.GetDiagnosticCount() == 0);
        CHECK(engine.GetErrorCount() == 0);
        CHECK(engine.GetWarningCount() == 0);

        CHECK_FALSE(engine.HasErrors());
        CHECK_FALSE(engine.HasWarnings());
        CHECK_FALSE(engine.HasFatalError());
    }

    TEST_CASE("Default error limit is twenty") {
        DiagnosticEngine engine;

        CHECK(engine.GetOptions().errorLimit == 20);
    }

    TEST_CASE("Reporting alone does not emit a diagnostic") {
        DiagnosticEngine engine;

        auto builder = engine.Report(DiagnosticID::InvalidUTF8);

        CHECK(builder.IsActive());
        CHECK(engine.GetDiagnosticCount() == 0);
    }

    TEST_CASE("Explicit emission records a diagnostic") {
        DiagnosticEngine engine;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();

        CHECK(engine.GetDiagnosticCount() == 1);
        CHECK(engine.GetErrorCount() == 1);
        CHECK(engine.HasErrors());

        CHECK_FALSE(engine.HasFatalError());
    }

    TEST_CASE("Engine accepts standalone diagnostics") {
        DiagnosticEngine engine;

        Diagnostic diagnostic{DiagnosticID::FileOpenFailed};

        engine.Emit(std::move(diagnostic));

        CHECK(engine.GetDiagnosticCount() == 1);
        CHECK(engine.HasErrors());
    }

    TEST_CASE("Diagnostics preserve emission order") {
        DiagnosticEngine engine;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();
        engine.Report(DiagnosticID::UnexpectedCharacter).Emit();
        engine.Report(DiagnosticID::InvalidBinaryDigit).Emit();

        const auto diagnostics = engine.GetDiagnostics();

        REQUIRE(diagnostics.size() == 3);

        CHECK(diagnostics[0].GetID() == DiagnosticID::InvalidUTF8);
        CHECK(diagnostics[1].GetID() == DiagnosticID::UnexpectedCharacter);
        CHECK(diagnostics[2].GetID() == DiagnosticID::InvalidBinaryDigit);
    }

    TEST_CASE("Fatal diagnostics prevent further emission") {
        DiagnosticEngine engine;

        engine.Report(DiagnosticID::TooManyFiles).Emit();
        engine.Report(DiagnosticID::InvalidUTF8).Emit();

        CHECK(engine.HasFatalError());
        CHECK(engine.GetDiagnosticCount() == 1);
        CHECK(engine.GetErrorCount() == 1);
    }

    TEST_CASE("Reaching the error limit emits a fatal diagnostic") {
        DiagnosticEngine engine{DiagnosticOptions{.errorLimit = 3}};

        for (int i = 0; i < 3; ++i) {
            engine.Report(DiagnosticID::InvalidUTF8).Emit();
        }

        CHECK(engine.HasFatalError());
        CHECK(engine.GetErrorCount() == 4);
        CHECK(engine.GetDiagnosticCount() == 4);

        const auto diagnostics = engine.GetDiagnostics();

        REQUIRE(diagnostics.size() == 4);

        CHECK(diagnostics.back().GetID() == DiagnosticID::TooManyErrors);
    }

    TEST_CASE("Error limit suppresses subsequent diagnostics") {
        DiagnosticEngine engine{DiagnosticOptions{.errorLimit = 1}};

        for (int i = 0; i < 100; ++i) {
            engine.Report(DiagnosticID::InvalidUTF8).Emit();
        }

        CHECK(engine.GetDiagnosticCount() == 2);
        CHECK(engine.HasFatalError());
    }

    TEST_CASE("Zero error limit allows unlimited errors") {
        DiagnosticEngine engine{DiagnosticOptions{.errorLimit = 0}};

        for (int i = 0; i < 100; ++i) {
            engine.Report(DiagnosticID::InvalidUTF8).Emit();
        }

        CHECK(engine.GetErrorCount() == 100);
        CHECK(engine.GetDiagnosticCount() == 100);

        CHECK_FALSE(engine.HasFatalError());
    }

    TEST_CASE("Fatal errors do not trigger duplicate limit diagnostics") {
        DiagnosticEngine engine{DiagnosticOptions{.errorLimit = 1}};

        engine.Report(DiagnosticID::TooManyFiles).Emit();

        CHECK(engine.GetDiagnosticCount() == 1);
        CHECK(engine.GetErrorCount() == 1);
        CHECK(engine.HasFatalError());
    }

    TEST_CASE("Clearing resets diagnostic state") {
        DiagnosticEngine engine;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();
        engine.Report(DiagnosticID::TooManyFiles).Emit();

        engine.Clear();

        CHECK(engine.GetDiagnosticCount() == 0);
        CHECK(engine.GetErrorCount() == 0);
        CHECK(engine.GetWarningCount() == 0);

        CHECK_FALSE(engine.HasErrors());
        CHECK_FALSE(engine.HasFatalError());
    }

    TEST_CASE("Clearing preserves engine configuration") {
        DiagnosticEngine engine{DiagnosticOptions{.errorLimit = 42}};

        engine.Clear();

        CHECK(engine.GetOptions().errorLimit == 42);
    }

    TEST_CASE("Engine can be reused after clearing") {
        DiagnosticEngine engine;

        engine.Report(DiagnosticID::TooManyFiles).Emit();

        engine.Clear();

        engine.Report(DiagnosticID::InvalidUTF8).Emit();

        CHECK(engine.GetDiagnosticCount() == 1);
        CHECK(engine.HasErrors());
        CHECK_FALSE(engine.HasFatalError());
    }

    TEST_CASE("Engine preserves complete diagnostic information") {
        SourceManager sources;
        DiagnosticEngine engine;

        auto file = sources.AddBuffer("main.mosh", "0b102");

        REQUIRE(file.has_value());

        SourceLocation location{*file, 4};
        SourceRange range{location, 1};

        engine.Report(DiagnosticID::InvalidBinaryDigit, location)
            .Primary(range, "invalid digit '{}'", '2')
            .Note("Binary literals represent base-2 numbers")
            .Help("Use only '0' and '1'")
            .Emit();

        const auto diagnostics = engine.GetDiagnostics();

        REQUIRE(diagnostics.size() == 1);

        const auto& diagnostic = diagnostics.front();

        CHECK(diagnostic.GetLocation() == location);

        REQUIRE(diagnostic.GetPrimaryLabel().has_value());

        CHECK(diagnostic.GetPrimaryLabel()->range == range);
        CHECK(diagnostic.GetPrimaryLabel()->message == "invalid digit '2'");

        REQUIRE(diagnostic.GetRemarks().size() == 2);

        CHECK(diagnostic.GetRemarks()[0].kind == DiagnosticRemarkKind::Note);
        CHECK(diagnostic.GetRemarks()[1].kind == DiagnosticRemarkKind::Help);
    }
}

static_assert(!std::is_copy_constructible_v<DiagnosticEngine>);
static_assert(!std::is_copy_assignable_v<DiagnosticEngine>);
static_assert(!std::is_move_constructible_v<DiagnosticEngine>);
static_assert(!std::is_move_assignable_v<DiagnosticEngine>);

} // namespace Moshiro

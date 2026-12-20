#include <Moshiro/Basic/SourceManager.hpp>
#include <Moshiro/Diagnostics/DiagnosticEngine.hpp>
#include <Moshiro/Frontend/SourceLoader.hpp>

#include <doctest/doctest.h>
#include <filesystem>
#include <string>


namespace Moshiro {

namespace {

struct SourceLoaderFixture {
    SourceManager sources;
    DiagnosticEngine diagnostics;
    SourceLoader loader{sources, diagnostics};
};

} // namespace

TEST_SUITE("Frontend.SourceLoader") {
    TEST_CASE_FIXTURE(SourceLoaderFixture, "Valid source is accepted") {
        auto file = loader.LoadMemory("main.mosh", "health := 100");

        REQUIRE(file.has_value());

        CHECK(sources.IsValid(*file));
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Empty source is accepted") {
        auto file = loader.LoadMemory("empty.mosh", "");

        REQUIRE(file.has_value());

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Source without final newline is accepted") {
        auto file = loader.LoadMemory("main.mosh", "Hello");

        CHECK(file.has_value());
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "UTF-8 source is accepted") {
        auto file = loader.LoadMemory("main.mosh", "message := \"\xF0\x9F\x8D\x84\"");

        CHECK(file.has_value());
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Initial BOM is accepted and preserved") {
        const std::string source = "\xEF\xBB\xBF"
                                   "Hello";

        auto file = loader.LoadMemory("main.mosh", source);

        REQUIRE(file.has_value());

        CHECK(sources.GetText(*file) == source);
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Duplicate initial BOM is rejected") {
        auto file = loader.LoadMemory("main.mosh", "\xEF\xBB\xBF\xEF\xBB\xBF"
                                                   "Hello");

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::InvalidByteOrderMark);
        CHECK(errors[0].GetLocation().GetOffset() == 3);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Mixed line endings are accepted") {
        auto file = loader.LoadMemory("main.mosh", "First\r\nSecond\nThird");

        CHECK(file.has_value());
        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Standalone carriage returns are rejected") {
        auto file = loader.LoadMemory("main.mosh", "Hello\rWorld");

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::InvalidLineEnding);
        CHECK(errors[0].GetLocation().GetOffset() == 5);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Multiple invalid line endings are reported") {
        auto file = loader.LoadMemory("main.mosh", "A\rB\rC");

        CHECK_FALSE(file.has_value());
        CHECK(diagnostics.GetErrorCount() == 2);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Invalid UTF-8 is rejected") {
        auto file = loader.LoadMemory("main.mosh", "Hello\xFF");

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::InvalidUTF8);
        CHECK(errors[0].GetLocation().GetOffset() == 5);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Truncated UTF-8 is rejected") {
        auto file = loader.LoadMemory("main.mosh", "A\xE2\x82");

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::InvalidUTF8);
        CHECK(errors[0].GetLocation().GetOffset() == 1);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Invalid source remains available for diagnostics") {
        auto file = loader.LoadMemory("main.mosh", "\xFF");

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        const auto location = errors.front().GetLocation();

        CHECK(sources.IsValid(location));
        CHECK(sources.GetFileCount() == 1);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Missing file produces a diagnostic") {
        auto file = loader.LoadFile("__moshiro_nonexistent_source_file__.mosh");

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::FileOpenFailed);
        CHECK_FALSE(errors[0].HasLocation());
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Valid filesystem source is accepted") {
        const auto path = std::filesystem::path{MOSHIRO_FIXTURES_DIR} / "Basic" / "Simple.mosh";

        auto file = loader.LoadFile(path);

        REQUIRE(file.has_value());

        CHECK_FALSE(diagnostics.HasErrors());
        CHECK(sources.IsValid(*file));
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Fatal diagnostics prevent further source loading") {
        diagnostics.Report(DiagnosticID::TooManyFiles).Emit();

        auto file = loader.LoadMemory("main.mosh", "Hello");

        CHECK_FALSE(file.has_value());
        CHECK(sources.GetFileCount() == 0);
    }

    TEST_CASE_FIXTURE(
        SourceLoaderFixture, "Previous nonfatal errors do not prevent valid source loading") {
        auto invalid = loader.LoadMemory("invalid.mosh", "\xFF");
        auto valid = loader.LoadMemory("valid.mosh", "Hello");

        CHECK_FALSE(invalid.has_value());
        CHECK(valid.has_value());

        CHECK(diagnostics.GetErrorCount() == 1);
    }
}

} // namespace Moshiro

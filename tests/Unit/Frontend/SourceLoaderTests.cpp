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

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Physical null characters are rejected") {
        const std::string source{"Hello\0World", 11};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());
        CHECK(diagnostics.HasErrors());
        CHECK_FALSE(diagnostics.HasFatalError());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 5);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "A leading null character is rejected") {
        const std::string source{"\0Hello", 6};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 0);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "A trailing null character is rejected") {
        const std::string source{"Hello\0", 6};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 5);
    }

    TEST_CASE_FIXTURE(
        SourceLoaderFixture, "A source containing only a null character is rejected") {
        const std::string source(1, '\0');

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 0);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Multiple null characters are reported") {
        const std::string source{"A\0B\0C", 5};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());
        CHECK(diagnostics.GetErrorCount() == 2);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 2);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 1);

        CHECK(errors[1].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[1].GetLocation().GetOffset() == 3);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Null characters inside comments are rejected") {
        const std::string source{"// A\0B", 6};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 4);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Null characters inside string literals are rejected") {
        const std::string source{"\"A\0B\"", 5};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 2);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Null characters inside raw strings are rejected") {
        const std::string source{"`A\0B`", 5};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 2);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Escaped null characters are accepted") {
        const std::string source = R"(message := "Hello\0World")";

        const auto file = loader.LoadMemory("main.mosh", source);

        REQUIRE(file.has_value());

        CHECK_FALSE(diagnostics.HasErrors());
        CHECK(sources.GetText(*file) == source);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Null escape spellings are preserved") {
        const std::string source = R"("\0" "\x00" "\u{0}")";

        const auto file = loader.LoadMemory("main.mosh", source);

        REQUIRE(file.has_value());

        CHECK_FALSE(diagnostics.HasErrors());
        CHECK(sources.GetText(*file) == source);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Null character diagnostics use UTF-8 byte offsets") {
        const std::string source{"\xC3\xA9\0X", 4};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 2);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture, "Null character diagnostics preserve BOM offsets") {
        const std::string source{"\xEF\xBB\xBF\0X", 5};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 3);
    }

    TEST_CASE_FIXTURE(
        SourceLoaderFixture, "Null characters and invalid line endings are both reported") {
        const std::string source{"A\0B\rC", 5};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 2);

        CHECK(errors[0].GetID() == DiagnosticID::NullCharacterInSource);
        CHECK(errors[0].GetLocation().GetOffset() == 1);

        CHECK(errors[1].GetID() == DiagnosticID::InvalidLineEnding);
        CHECK(errors[1].GetLocation().GetOffset() == 3);
    }

    TEST_CASE_FIXTURE(SourceLoaderFixture,
        "Sources containing null characters remain available for diagnostics") {
        const std::string source{"A\0B", 3};

        const auto file = loader.LoadMemory("main.mosh", source);

        CHECK_FALSE(file.has_value());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        const auto location = errors.front().GetLocation();

        CHECK(sources.IsValid(location));

        const auto text = sources.GetText(location.GetFileID());

        REQUIRE(text.has_value());

        CHECK(text->size() == 3);
        CHECK(*text == source);
    }
}

} // namespace Moshiro

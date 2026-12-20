#include <Moshiro/Basic/Version.hpp>
#include <Moshiro/Driver/CompilerDriver.hpp>

#include <cstdlib>
#include <doctest/doctest.h>
#include <filesystem>
#include <sstream>
#include <string>


namespace Moshiro {

namespace {

struct CompilerDriverFixture {
    std::ostringstream output;
    std::ostringstream errors;

    CompilerDriver driver{output, errors};
    CommandLineOptions options;

    CompilerDriverFixture() {
        options.color = ColorPreference::Never;
    }

    [[nodiscard]]
    static std::filesystem::path GetFixturePath(const std::string& filename) {
        return std::filesystem::path{MOSHIRO_FIXTURES_DIR} / "Basic" / filename;
    }
};

} // namespace

TEST_SUITE("Driver.CompilerDriver") {

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Help action") {
        options.action = CompilerAction::Help;

        CHECK(driver.Run(options) == EXIT_SUCCESS);

        CHECK(output.str().contains("Moshiro Compiler"));
        CHECK(output.str().contains("Usage:"));
        CHECK(output.str().contains("--help"));
        CHECK(output.str().contains("--version"));
        CHECK(output.str().contains("--check"));
        CHECK(output.str().contains("--color"));
        CHECK(output.str().contains("--error-limit"));

        CHECK(errors.str().empty());
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Version action") {
        options.action = CompilerAction::Version;

        CHECK(driver.Run(options) == EXIT_SUCCESS);

        CHECK(output.str() == "Moshiro Compiler " + std::string{GetVersion()} + "\n");

        CHECK(errors.str().empty());
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Missing input files") {
        CHECK(driver.Run(options) == EXIT_FAILURE);

        CHECK(output.str().empty());
        CHECK(errors.str().contains("no input files"));
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Valid source file") {
        options.inputFiles.push_back(GetFixturePath("Simple.mosh"));

        CHECK(driver.Run(options) == EXIT_SUCCESS);

        CHECK(output.str().empty());
        CHECK(errors.str().empty());
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Empty source file") {
        options.inputFiles.push_back(GetFixturePath("Empty.mosh"));

        CHECK(driver.Run(options) == EXIT_SUCCESS);

        CHECK(output.str().empty());
        CHECK(errors.str().empty());
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Missing source file") {
        options.inputFiles.push_back(GetFixturePath("Missing.mosh"));

        CHECK(driver.Run(options) == EXIT_FAILURE);

        CHECK(output.str().empty());
        CHECK_FALSE(errors.str().empty());
        CHECK(errors.str().contains("Missing.mosh"));
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Multiple valid source files") {
        options.inputFiles.push_back(GetFixturePath("Simple.mosh"));
        options.inputFiles.push_back(GetFixturePath("Empty.mosh"));

        CHECK(driver.Run(options) == EXIT_SUCCESS);

        CHECK(output.str().empty());
        CHECK(errors.str().empty());
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Multiple missing source files") {
        options.inputFiles.push_back(GetFixturePath("MissingFirst.mosh"));
        options.inputFiles.push_back(GetFixturePath("MissingSecond.mosh"));

        CHECK(driver.Run(options) == EXIT_FAILURE);

        CHECK(output.str().empty());
        CHECK(errors.str().contains("MissingFirst.mosh"));
        CHECK(errors.str().contains("MissingSecond.mosh"));
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Mixed valid and invalid files") {
        options.inputFiles.push_back(GetFixturePath("MissingFirst.mosh"));
        options.inputFiles.push_back(GetFixturePath("Simple.mosh"));
        options.inputFiles.push_back(GetFixturePath("MissingSecond.mosh"));

        CHECK(driver.Run(options) == EXIT_FAILURE);

        CHECK(output.str().empty());
        CHECK(errors.str().contains("MissingFirst.mosh"));
        CHECK(errors.str().contains("MissingSecond.mosh"));
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Error limit stops compilation") {
        options.errorLimit = 1;

        options.inputFiles.push_back(GetFixturePath("MissingFirst.mosh"));
        options.inputFiles.push_back(GetFixturePath("MissingSecond.mosh"));

        CHECK(driver.Run(options) == EXIT_FAILURE);

        CHECK(errors.str().contains("MissingFirst.mosh"));
        CHECK_FALSE(errors.str().contains("MissingSecond.mosh"));
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Unlimited errors") {
        options.errorLimit = 0;

        options.inputFiles.push_back(GetFixturePath("MissingFirst.mosh"));
        options.inputFiles.push_back(GetFixturePath("MissingSecond.mosh"));
        options.inputFiles.push_back(GetFixturePath("MissingThird.mosh"));

        CHECK(driver.Run(options) == EXIT_FAILURE);

        CHECK(errors.str().contains("MissingFirst.mosh"));
        CHECK(errors.str().contains("MissingSecond.mosh"));
        CHECK(errors.str().contains("MissingThird.mosh"));
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Disabled diagnostic colors") {
        options.color = ColorPreference::Never;
        options.inputFiles.push_back(GetFixturePath("Missing.mosh"));

        CHECK(driver.Run(options) == EXIT_FAILURE);

        CHECK_FALSE(errors.str().empty());
        CHECK_FALSE(errors.str().contains("\x1b["));
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Forced diagnostic colors") {
        options.color = ColorPreference::Always;
        options.inputFiles.push_back(GetFixturePath("Missing.mosh"));

        CHECK(driver.Run(options) == EXIT_FAILURE);

        CHECK(errors.str().contains("\x1b["));
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Automatic colors on memory streams") {
        options.color = ColorPreference::Auto;
        options.inputFiles.push_back(GetFixturePath("Missing.mosh"));

        CHECK(driver.Run(options) == EXIT_FAILURE);

        CHECK_FALSE(errors.str().empty());
        CHECK_FALSE(errors.str().contains("\x1b["));
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Driver can be reused after failure") {
        options.inputFiles.push_back(GetFixturePath("Missing.mosh"));

        REQUIRE(driver.Run(options) == EXIT_FAILURE);

        output.str("");
        output.clear();

        errors.str("");
        errors.clear();

        options.inputFiles.clear();
        options.inputFiles.push_back(GetFixturePath("Simple.mosh"));

        CHECK(driver.Run(options) == EXIT_SUCCESS);

        CHECK(output.str().empty());
        CHECK(errors.str().empty());
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Help ignores input files") {
        options.action = CompilerAction::Help;
        options.inputFiles.push_back(GetFixturePath("Missing.mosh"));

        CHECK(driver.Run(options) == EXIT_SUCCESS);

        CHECK(output.str().contains("Usage:"));
        CHECK(errors.str().empty());
    }

    TEST_CASE_FIXTURE(CompilerDriverFixture, "Version ignores input files") {
        options.action = CompilerAction::Version;
        options.inputFiles.push_back(GetFixturePath("Missing.mosh"));

        CHECK(driver.Run(options) == EXIT_SUCCESS);

        CHECK(output.str().contains(GetVersion()));
        CHECK(errors.str().empty());
    }

} // TEST_SUITE

} // namespace Moshiro

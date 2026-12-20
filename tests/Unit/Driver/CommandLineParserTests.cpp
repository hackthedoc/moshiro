#include <Moshiro/Driver/CommandLineParser.hpp>

#include <doctest/doctest.h>
#include <initializer_list>
#include <string_view>


namespace Moshiro {

namespace {

[[nodiscard]]
std::expected<CommandLineOptions, std::string> Parse(
    std::initializer_list<std::string_view> arguments) {
    return ParseCommandLine(std::span<const std::string_view>{arguments.begin(), arguments.size()});
}

} // namespace

TEST_SUITE("Driver.CommandLineParser") {

    TEST_CASE("Default compiler options") {
        const auto result = Parse({"main.mosh"});

        REQUIRE(result.has_value());

        CHECK(result->action == CompilerAction::Check);
        CHECK(result->color == ColorPreference::Auto);
        CHECK(result->errorLimit == 20);

        REQUIRE(result->inputFiles.size() == 1);
        CHECK(result->inputFiles[0] == "main.mosh");
    }

    TEST_CASE("Missing input files") {
        SUBCASE("No arguments") {
            const auto result = Parse({});

            REQUIRE_FALSE(result.has_value());
            CHECK(result.error() == "no input files");
        }

        SUBCASE("Explicit check without input") {
            const auto result = Parse({"--check"});

            REQUIRE_FALSE(result.has_value());
            CHECK(result.error() == "no input files");
        }

        SUBCASE("Options without input") {
            const auto result = Parse({"--color=always", "--error-limit=5"});

            REQUIRE_FALSE(result.has_value());
            CHECK(result.error() == "no input files");
        }
    }

    TEST_CASE("Compiler actions") {
        SUBCASE("Long help option") {
            const auto result = Parse({"--help"});

            REQUIRE(result.has_value());
            CHECK(result->action == CompilerAction::Help);
            CHECK(result->inputFiles.empty());
        }

        SUBCASE("Short help option") {
            const auto result = Parse({"-h"});

            REQUIRE(result.has_value());
            CHECK(result->action == CompilerAction::Help);
        }

        SUBCASE("Version option") {
            const auto result = Parse({"--version"});

            REQUIRE(result.has_value());
            CHECK(result->action == CompilerAction::Version);
            CHECK(result->inputFiles.empty());
        }

        SUBCASE("Explicit check") {
            const auto result = Parse({"--check", "main.mosh"});

            REQUIRE(result.has_value());
            CHECK(result->action == CompilerAction::Check);
        }
    }

    TEST_CASE("Compiler action precedence") {
        SUBCASE("Help before version") {
            const auto result = Parse({"--help", "--version"});

            REQUIRE(result.has_value());
            CHECK(result->action == CompilerAction::Help);
        }

        SUBCASE("Help after version") {
            const auto result = Parse({"--version", "--help"});

            REQUIRE(result.has_value());
            CHECK(result->action == CompilerAction::Help);
        }

        SUBCASE("Version before check") {
            const auto result = Parse({"--version", "--check"});

            REQUIRE(result.has_value());
            CHECK(result->action == CompilerAction::Version);
        }

        SUBCASE("Repeated help") {
            const auto result = Parse({"-h", "--help", "-h"});

            REQUIRE(result.has_value());
            CHECK(result->action == CompilerAction::Help);
        }
    }

    TEST_CASE("Color preferences") {
        SUBCASE("Automatic colors") {
            const auto result = Parse({"--color=auto", "main.mosh"});

            REQUIRE(result.has_value());
            CHECK(result->color == ColorPreference::Auto);
        }

        SUBCASE("Always enable colors") {
            const auto result = Parse({"--color=always", "main.mosh"});

            REQUIRE(result.has_value());
            CHECK(result->color == ColorPreference::Always);
        }

        SUBCASE("Never enable colors") {
            const auto result = Parse({"--color=never", "main.mosh"});

            REQUIRE(result.has_value());
            CHECK(result->color == ColorPreference::Never);
        }

        SUBCASE("Last preference wins") {
            const auto result = Parse({
                "--color=always",
                "--color=never",
                "--color=auto",
                "main.mosh",
            });

            REQUIRE(result.has_value());
            CHECK(result->color == ColorPreference::Auto);
        }
    }

    TEST_CASE("Invalid color preferences") {
        for (const auto argument : {
                 "--color=",
                 "--color=yes",
                 "--color=no",
                 "--color=Always",
                 "--color=1",
                 "--color=auto ",
             }) {
            CAPTURE(argument);

            const auto result = Parse({argument, "main.mosh"});

            REQUIRE_FALSE(result.has_value());
            CHECK(result.error().contains("invalid color preference"));
        }
    }

    TEST_CASE("Error limits") {
        SUBCASE("Positive limit") {
            const auto result = Parse({"--error-limit=42", "main.mosh"});

            REQUIRE(result.has_value());
            CHECK(result->errorLimit == 42);
        }

        SUBCASE("Unlimited errors") {
            const auto result = Parse({"--error-limit=0", "main.mosh"});

            REQUIRE(result.has_value());
            CHECK(result->errorLimit == 0);
        }

        SUBCASE("Leading zeros") {
            const auto result = Parse({"--error-limit=0005", "main.mosh"});

            REQUIRE(result.has_value());
            CHECK(result->errorLimit == 5);
        }

        SUBCASE("Last limit wins") {
            const auto result = Parse({
                "--error-limit=5",
                "--error-limit=100",
                "main.mosh",
            });

            REQUIRE(result.has_value());
            CHECK(result->errorLimit == 100);
        }
    }

    TEST_CASE("Invalid error limits") {
        for (const auto argument : {
                 "--error-limit=",
                 "--error-limit=-1",
                 "--error-limit=+1",
                 "--error-limit=abc",
                 "--error-limit=12abc",
                 "--error-limit=1.5",
                 "--error-limit= 42",
                 "--error-limit=42 ",
                 "--error-limit=0xFF",
                 "--error-limit=999999999999999999999999999999999",
             }) {
            CAPTURE(argument);

            const auto result = Parse({argument, "main.mosh"});

            REQUIRE_FALSE(result.has_value());
            CHECK(result.error().contains("invalid error limit"));
        }
    }

    TEST_CASE("Multiple input files preserve their order") {
        const auto result = Parse({
            "first.mosh",
            "second.mosh",
            "third.mosh",
        });

        REQUIRE(result.has_value());
        REQUIRE(result->inputFiles.size() == 3);

        CHECK(result->inputFiles[0] == "first.mosh");
        CHECK(result->inputFiles[1] == "second.mosh");
        CHECK(result->inputFiles[2] == "third.mosh");
    }

    TEST_CASE("Options and input files can be interleaved") {
        const auto result = Parse({
            "first.mosh",
            "--color=always",
            "second.mosh",
            "--error-limit=10",
            "third.mosh",
            "--check",
        });

        REQUIRE(result.has_value());

        CHECK(result->action == CompilerAction::Check);
        CHECK(result->color == ColorPreference::Always);
        CHECK(result->errorLimit == 10);

        REQUIRE(result->inputFiles.size() == 3);

        CHECK(result->inputFiles[0] == "first.mosh");
        CHECK(result->inputFiles[1] == "second.mosh");
        CHECK(result->inputFiles[2] == "third.mosh");
    }

    TEST_CASE("Input file paths are preserved") {
        SUBCASE("Path containing spaces") {
            const auto result = Parse({"my project/main.mosh"});

            REQUIRE(result.has_value());
            REQUIRE(result->inputFiles.size() == 1);

            CHECK(result->inputFiles[0] == "my project/main.mosh");
        }

        SUBCASE("Relative path") {
            const auto result = Parse({"../src/main.mosh"});

            REQUIRE(result.has_value());
            REQUIRE(result->inputFiles.size() == 1);

            CHECK(result->inputFiles[0] == "../src/main.mosh");
        }

        SUBCASE("Duplicate input files") {
            const auto result = Parse({"main.mosh", "main.mosh"});

            REQUIRE(result.has_value());
            REQUIRE(result->inputFiles.size() == 2);

            CHECK(result->inputFiles[0] == result->inputFiles[1]);
        }

        SUBCASE("Extension is not validated by the parser") {
            const auto result = Parse({"source.txt"});

            REQUIRE(result.has_value());
            REQUIRE(result->inputFiles.size() == 1);

            CHECK(result->inputFiles[0] == "source.txt");
        }
    }

    TEST_CASE("End of options marker") {
        SUBCASE("Filename beginning with a dash") {
            const auto result = Parse({"--", "-main.mosh"});

            REQUIRE(result.has_value());
            REQUIRE(result->inputFiles.size() == 1);

            CHECK(result->inputFiles[0] == "-main.mosh");
        }

        SUBCASE("Known options become filenames") {
            const auto result = Parse({"--", "--help", "--version"});

            REQUIRE(result.has_value());

            CHECK(result->action == CompilerAction::Check);

            REQUIRE(result->inputFiles.size() == 2);

            CHECK(result->inputFiles[0] == "--help");
            CHECK(result->inputFiles[1] == "--version");
        }

        SUBCASE("Repeated marker becomes a filename") {
            const auto result = Parse({"--", "--"});

            REQUIRE(result.has_value());
            REQUIRE(result->inputFiles.size() == 1);

            CHECK(result->inputFiles[0] == "--");
        }

        SUBCASE("Marker without input files") {
            const auto result = Parse({"--"});

            REQUIRE_FALSE(result.has_value());
            CHECK(result.error() == "no input files");
        }
    }

    TEST_CASE("Unknown options") {
        for (const auto argument : {
                 "--unknown",
                 "-x",
                 "-",
                 "--color",
                 "--error-limit",
                 "--help=true",
                 "--version=1",
                 "--check=false",
             }) {
            CAPTURE(argument);

            const auto result = Parse({argument, "main.mosh"});

            REQUIRE_FALSE(result.has_value());
            CHECK(result.error().contains("unknown option"));
            CHECK(result.error().contains(argument));
        }
    }

    TEST_CASE("Informational actions do not suppress invalid options") {
        SUBCASE("Help with unknown option") {
            const auto result = Parse({"--help", "--unknown"});

            REQUIRE_FALSE(result.has_value());
        }

        SUBCASE("Version with invalid error limit") {
            const auto result = Parse({"--version", "--error-limit=-1"});

            REQUIRE_FALSE(result.has_value());
        }
    }

    TEST_CASE("Empty arguments are rejected") {
        SUBCASE("Empty argument") {
            const auto result = Parse({""});

            REQUIRE_FALSE(result.has_value());
            CHECK(result.error() == "empty command-line argument");
        }

        SUBCASE("Empty argument after input file") {
            const auto result = Parse({"main.mosh", ""});

            REQUIRE_FALSE(result.has_value());
        }

        SUBCASE("Empty argument after end of options") {
            const auto result = Parse({"--", ""});

            REQUIRE_FALSE(result.has_value());
        }
    }

} // TEST_SUITE

} // namespace Moshiro

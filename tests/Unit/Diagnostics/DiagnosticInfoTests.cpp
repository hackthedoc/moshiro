#include <moshiro/Diagnostics/DiagnosticInfo.hpp>

#include <array>
#include <cstdint>
#include <doctest/doctest.h>

namespace Moshiro {
namespace {

constexpr auto AllDiagnosticIDs = std::array{
#define MOSHIRO_DIAGNOSTIC(Name, Code, Severity, Message) DiagnosticID::Name,
#include <Moshiro/Diagnostics/DiagnosticDefinitions.def>
#undef MOSHIRO_DIAGNOSTIC
};

} // namespace

TEST_SUITE("Diagnostics.DiagnosticInfo") {
    TEST_CASE("Diagnostic identifiers retain their assigned values") {
        CHECK(static_cast<std::uint16_t>(DiagnosticID::InvalidUTF8) == 10);

        CHECK(static_cast<std::uint16_t>(DiagnosticID::InvalidBinaryDigit) == 103);

        CHECK(static_cast<std::uint16_t>(DiagnosticID::TooManyErrors) == 90);
    }

    TEST_CASE("Diagnostic metadata preserves its identifier") {
        const auto info = GetDiagnosticInfo(DiagnosticID::InvalidUTF8);

        CHECK(info.id == DiagnosticID::InvalidUTF8);
    }

    TEST_CASE("Invalid UTF-8 is an error") {
        const auto info = GetDiagnosticInfo(DiagnosticID::InvalidUTF8);

        CHECK(info.severity == DiagnosticSeverity::Error);
        CHECK(IsError(info.severity));
        CHECK_FALSE(IsFatal(info.severity));
    }

    TEST_CASE("Exceeding the error limit is fatal") {
        const auto info = GetDiagnosticInfo(DiagnosticID::TooManyErrors);

        CHECK(info.severity == DiagnosticSeverity::Fatal);
        CHECK(IsError(info.severity));
        CHECK(IsFatal(info.severity));
    }

    TEST_CASE("Diagnostic messages are available") {
        const auto info = GetDiagnosticInfo(DiagnosticID::InvalidBinaryDigit);

        CHECK_FALSE(info.message.empty());
        CHECK(info.message == "invalid digit in binary literal");
    }

    TEST_CASE("Warnings are not errors by default") {
        CHECK_FALSE(IsError(DiagnosticSeverity::Warning));
        CHECK_FALSE(IsFatal(DiagnosticSeverity::Warning));
    }

    TEST_CASE("Notes and help do not represent errors") {
        CHECK_FALSE(IsError(DiagnosticSeverity::Note));
        CHECK_FALSE(IsError(DiagnosticSeverity::Help));
    }

    TEST_CASE("Every registered diagnostic has valid metadata") {
        for (const auto id : AllDiagnosticIDs) {
            CAPTURE(static_cast<unsigned>(id));

            const auto info = GetDiagnosticInfo(id);

            CHECK(info.id == id);
            CHECK(info.id != DiagnosticID::Invalid);
            CHECK_FALSE(info.message.empty());
        }
    }

    TEST_CASE("Every registered diagnostic has a recognized severity") {
        for (const auto id : AllDiagnosticIDs) {
            CAPTURE(static_cast<unsigned>(id));

            const auto info = GetDiagnosticInfo(id);

            CHECK(ToString(info.severity) != "unknown");
        }
    }

    TEST_CASE("Diagnostic identifiers fit the four-digit code format") {
        for (const auto id : AllDiagnosticIDs) {
            const auto code = static_cast<std::uint16_t>(id);

            CAPTURE(code);

            CHECK(code > 0);
            CHECK(code <= 9999);
        }
    }
}

static_assert(ToString(DiagnosticSeverity::Note) == "note");
static_assert(ToString(DiagnosticSeverity::Help) == "help");
static_assert(ToString(DiagnosticSeverity::Warning) == "warning");
static_assert(ToString(DiagnosticSeverity::Error) == "error");
static_assert(ToString(DiagnosticSeverity::Fatal) == "fatal");

static_assert(IsError(DiagnosticSeverity::Error));
static_assert(IsError(DiagnosticSeverity::Fatal));
static_assert(!IsError(DiagnosticSeverity::Warning));

} // namespace Moshiro

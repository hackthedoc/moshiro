#include <Moshiro/Diagnostics/DiagnosticID.hpp>

#include "LexerFixture.hpp"

namespace Moshiro {

TEST_SUITE("Lex.NumericLiteral") {
    TEST_CASE_FIXTURE(LexerFixture, "Decimal integers preserve their spelling") {
        auto lexer = CreateLexer("0 42 007 123456");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "0", 0);

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "42", 2, TokenFlags::LeadingSpace);

        CheckToken(
            lexer.NextToken(), TokenKind::IntegerLiteral, "007", 5, TokenFlags::LeadingSpace);

        CheckToken(
            lexer.NextToken(), TokenKind::IntegerLiteral, "123456", 9, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 15);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Decimal integers accept digit separators") {
        auto lexer = CreateLexer("1_000 1_2_3 0_0");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "1_000", 0);

        CheckToken(
            lexer.NextToken(), TokenKind::IntegerLiteral, "1_2_3", 6, TokenFlags::LeadingSpace);

        CheckToken(
            lexer.NextToken(), TokenKind::IntegerLiteral, "0_0", 12, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 15);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Integer signs remain separate operators") {
        auto lexer = CreateLexer("-42+17");

        CheckToken(lexer.NextToken(), TokenKind::Minus, "-", 0);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "42", 1);
        CheckToken(lexer.NextToken(), TokenKind::Plus, "+", 3);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "17", 4);

        CheckEOF(lexer.NextToken(), 6);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Integer literals have no lexical overflow") {
        const std::string source = "999999999999999999999999999999999999999999";

        auto lexer = CreateLexer(source);

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, source, 0);

        CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Trailing digit separators are rejected") {
        auto lexer = CreateLexer("123_");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "123_", 0);

        CheckEOF(lexer.NextToken(), 4);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::InvalidNumericSeparator);
        CHECK(errors[0].GetLocation().GetOffset() == 3);

        const auto& primary = errors[0].GetPrimaryLabel();

        REQUIRE(primary.has_value());

        CHECK(primary->range.GetBegin().GetOffset() == 3);
        CHECK(primary->range.GetLength() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Repeated digit separators report one error") {
        auto lexer = CreateLexer("1___000");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "1___000", 0);

        CheckEOF(lexer.NextToken(), 7);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::InvalidNumericSeparator);
        CHECK(errors[0].GetLocation().GetOffset() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Invalid integers preserve subsequent tokens") {
        auto lexer = CreateLexer("12__34+56");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "12__34", 0);
        CheckToken(lexer.NextToken(), TokenKind::Plus, "+", 6);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "56", 7);

        CheckEOF(lexer.NextToken(), 9);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Binary integer literals") {
        auto lexer = CreateLexer("0b0 0b1 0b1010 0b1111_0000");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "0b0", 0);

        CheckToken(
            lexer.NextToken(), TokenKind::IntegerLiteral, "0b1", 4, TokenFlags::LeadingSpace);

        CheckToken(
            lexer.NextToken(), TokenKind::IntegerLiteral, "0b1010", 8, TokenFlags::LeadingSpace);

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "0b1111_0000", 15,
            TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 26);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Octal integer literals") {
        auto lexer = CreateLexer("0o0 0o755 0o7_7_7");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "0o0", 0);

        CheckToken(
            lexer.NextToken(), TokenKind::IntegerLiteral, "0o755", 4, TokenFlags::LeadingSpace);

        CheckToken(
            lexer.NextToken(), TokenKind::IntegerLiteral, "0o7_7_7", 10, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 17);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Hexadecimal digits accept both cases") {
        auto lexer = CreateLexer("0xFF 0xff 0xDeAd_BeEf");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "0xFF", 0);

        CheckToken(
            lexer.NextToken(), TokenKind::IntegerLiteral, "0xff", 5, TokenFlags::LeadingSpace);

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "0xDeAd_BeEf", 10,
            TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 21);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Hexadecimal e is a digit") {
        auto lexer = CreateLexer("0x1e+2");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "0x1e", 0);
        CheckToken(lexer.NextToken(), TokenKind::Plus, "+", 4);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "2", 5);

        CheckEOF(lexer.NextToken(), 6);

        CHECK_FALSE(diagnostics.HasErrors());
    }
    TEST_CASE("Malformed prefixed integer literals") {
        struct TestCase {
            const char* source;
            DiagnosticID diagnostic;
            std::uint32_t offset;
            std::uint32_t length;
        };

        constexpr TestCase cases[] = {
            {"0b", DiagnosticID::MissingBaseDigits, 0, 2},
            {"0o", DiagnosticID::MissingBaseDigits, 0, 2},
            {"0x", DiagnosticID::MissingBaseDigits, 0, 2},

            {"0b2", DiagnosticID::InvalidBinaryDigit, 2, 1},
            {"0b102", DiagnosticID::InvalidBinaryDigit, 4, 1},
            {"0o89", DiagnosticID::InvalidOctalDigit, 2, 1},
            {"0o778", DiagnosticID::InvalidOctalDigit, 4, 1},
            {"0xGG", DiagnosticID::InvalidHexadecimalDigit, 2, 1},
            {"0xFFG", DiagnosticID::UnsupportedNumericSuffix, 4, 1},

            {"0B101", DiagnosticID::InvalidBasePrefix, 1, 1},
            {"0O755", DiagnosticID::InvalidBasePrefix, 1, 1},
            {"0XFF", DiagnosticID::InvalidBasePrefix, 1, 1},

            {"0x_FF", DiagnosticID::InvalidNumericSeparator, 2, 1},
            {"0b_10", DiagnosticID::InvalidNumericSeparator, 2, 1},
            {"0o7_", DiagnosticID::InvalidNumericSeparator, 3, 1},
            {"0xA__B", DiagnosticID::InvalidNumericSeparator, 3, 1},

            {"0b_", DiagnosticID::InvalidNumericSeparator, 2, 1},
            {"0o_", DiagnosticID::InvalidNumericSeparator, 2, 1},
            {"0x_", DiagnosticID::InvalidNumericSeparator, 2, 1},

            {"0b1__0", DiagnosticID::InvalidNumericSeparator, 3, 1},
            {"0o7__1", DiagnosticID::InvalidNumericSeparator, 3, 1},
            {"0xF__F", DiagnosticID::InvalidNumericSeparator, 3, 1},

            {"0b1_2", DiagnosticID::InvalidNumericSeparator, 3, 1},
            {"0o7_8", DiagnosticID::InvalidNumericSeparator, 3, 1},
            {"0xF_G", DiagnosticID::InvalidNumericSeparator, 3, 1},

            {"0b1_", DiagnosticID::InvalidNumericSeparator, 3, 1},
            {"0xFF_", DiagnosticID::InvalidNumericSeparator, 4, 1},
        };

        for (const auto& test : cases) {
            CAPTURE(test.source);

            LexerFixture fixture;

            const std::string source = test.source;

            auto lexer = fixture.CreateLexer(source);

            fixture.CheckToken(lexer.NextToken(), TokenKind::Invalid, source, 0);

            fixture.CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

            const auto errors = fixture.diagnostics.GetDiagnostics();

            REQUIRE(errors.size() == 1);

            CHECK(errors[0].GetID() == test.diagnostic);
            CHECK(errors[0].GetLocation().GetOffset() == test.offset);

            const auto& primary = errors[0].GetPrimaryLabel();

            REQUIRE(primary.has_value());

            CHECK(primary->range.GetBegin().GetOffset() == test.offset);
            CHECK(primary->range.GetLength() == test.length);
        }
    }

    TEST_CASE_FIXTURE(LexerFixture, "Invalid base digits preserve operators") {
        auto lexer = CreateLexer("0b10201+42");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "0b10201", 0);
        CheckToken(lexer.NextToken(), TokenKind::Plus, "+", 7);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "42", 8);

        CheckEOF(lexer.NextToken(), 10);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Invalid separators consume identifier tails") {
        auto lexer = CreateLexer("123_abc+42");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "123_abc", 0);
        CheckToken(lexer.NextToken(), TokenKind::Plus, "+", 7);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "42", 8);

        CheckEOF(lexer.NextToken(), 10);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::InvalidNumericSeparator);
        CHECK(errors[0].GetLocation().GetOffset() == 3);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Leading underscores belong to identifiers") {
        auto lexer = CreateLexer("_123 _0xFF _1_000");

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "_123", 0);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "_0xFF", 5, TokenFlags::LeadingSpace);

        CheckToken(
            lexer.NextToken(), TokenKind::Identifier, "_1_000", 11, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 17);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Decimal floating-point literals") {
        auto lexer = CreateLexer("0.0 1.5 3.14159 007.50");

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "0.0", 0);

        CheckToken(
            lexer.NextToken(), TokenKind::FloatingPointLiteral, "1.5", 4, TokenFlags::LeadingSpace);

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "3.14159", 8,
            TokenFlags::LeadingSpace);

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "007.50", 16,
            TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 22);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Floating-point literals accept digit separators") {
        auto lexer = CreateLexer("1_000.000_001");

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "1_000.000_001", 0);

        CheckEOF(lexer.NextToken(), 13);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Floating-point signs remain separate operators") {
        auto lexer = CreateLexer("-1.5+2.5");

        CheckToken(lexer.NextToken(), TokenKind::Minus, "-", 0);

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "1.5", 1);

        CheckToken(lexer.NextToken(), TokenKind::Plus, "+", 4);

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "2.5", 5);

        CheckEOF(lexer.NextToken(), 8);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "A trailing dot remains punctuation") {
        auto lexer = CreateLexer("1.");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "1", 0);
        CheckToken(lexer.NextToken(), TokenKind::Dot, ".", 1);

        CheckEOF(lexer.NextToken(), 2);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "A leading dot remains punctuation") {
        auto lexer = CreateLexer(".5");

        CheckToken(lexer.NextToken(), TokenKind::Dot, ".", 0);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "5", 1);

        CheckEOF(lexer.NextToken(), 2);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Integer literals preserve member access") {
        auto lexer = CreateLexer("1.value");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "1", 0);
        CheckToken(lexer.NextToken(), TokenKind::Dot, ".", 1);
        CheckToken(lexer.NextToken(), TokenKind::Identifier, "value", 2);

        CheckEOF(lexer.NextToken(), 7);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "A dot followed by an underscore remains punctuation") {
        auto lexer = CreateLexer("1._5");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "1", 0);
        CheckToken(lexer.NextToken(), TokenKind::Dot, ".", 1);
        CheckToken(lexer.NextToken(), TokenKind::Identifier, "_5", 2);

        CheckEOF(lexer.NextToken(), 4);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Integer literals preserve range operators") {
        auto lexer = CreateLexer("1..10");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "1", 0);
        CheckToken(lexer.NextToken(), TokenKind::DotDot, "..", 1);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "10", 3);

        CheckEOF(lexer.NextToken(), 5);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Integer literals preserve inclusive ranges") {
        auto lexer = CreateLexer("1..=10");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "1", 0);
        CheckToken(lexer.NextToken(), TokenKind::DotDotEqual, "..=", 1);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "10", 4);

        CheckEOF(lexer.NextToken(), 6);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Floating-point literals preserve range operators") {
        auto lexer = CreateLexer("1.5..=2.5");

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "1.5", 0);
        CheckToken(lexer.NextToken(), TokenKind::DotDotEqual, "..=", 3);
        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "2.5", 6);

        CheckEOF(lexer.NextToken(), 9);

        CHECK_FALSE(diagnostics.HasErrors());
    }
    TEST_CASE("Invalid floating-point separators preserve the complete literal") {
        struct TestCase {
            const char* source;
            std::uint32_t offset;
        };

        constexpr TestCase cases[] = {
            {"1_.5", 1},
            {"1__0.5", 1},
            {"1.5_", 3},
            {"1.5__0", 3},
            {"1.25___00", 4},
            {"1__000.2__5", 1},
            {"1_000.2__5", 7},
        };

        for (const auto& test : cases) {
            CAPTURE(test.source);

            LexerFixture fixture;

            const std::string source = test.source;

            auto lexer = fixture.CreateLexer(source);

            fixture.CheckToken(lexer.NextToken(), TokenKind::Invalid, source, 0);

            fixture.CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

            const auto errors = fixture.diagnostics.GetDiagnostics();

            REQUIRE(errors.size() == 1);

            CHECK(errors[0].GetID() == DiagnosticID::InvalidNumericSeparator);
            CHECK(errors[0].GetLocation().GetOffset() == test.offset);

            const auto& primary = errors[0].GetPrimaryLabel();

            REQUIRE(primary.has_value());

            CHECK(primary->range.GetLength() == 1);
        }
    }

    TEST_CASE("Scientific notation produces floating-point literals") {
        constexpr const char* cases[] = {
            "1e3",
            "1E3",
            "1e+3",
            "1e-3",
            "1E+3",
            "1E-3",
            "0e0",
            "0.0e0",
            "1.25e-3",
            "6.022E23",
            "1_000e10",
            "1e1_000",
            "1_000.25e1_0",
            "1.0e999999999999999999999999",
        };

        for (const auto* test : cases) {
            CAPTURE(test);

            LexerFixture fixture;

            const std::string source = test;

            auto lexer = fixture.CreateLexer(source);

            fixture.CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, source, 0);

            fixture.CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

            CHECK_FALSE(fixture.diagnostics.HasErrors());
        }
    }

    TEST_CASE_FIXTURE(LexerFixture, "Exponent signs belong to the literal") {
        auto lexer = CreateLexer("-1e-3+2E+4");

        CheckToken(lexer.NextToken(), TokenKind::Minus, "-", 0);

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "1e-3", 1);

        CheckToken(lexer.NextToken(), TokenKind::Plus, "+", 5);

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "2E+4", 6);

        CheckEOF(lexer.NextToken(), 10);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Exponents preserve subsequent operators") {
        auto lexer = CreateLexer("1e3-2");

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "1e3", 0);

        CheckToken(lexer.NextToken(), TokenKind::Minus, "-", 3);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "2", 4);

        CheckEOF(lexer.NextToken(), 5);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Exponents preserve range operators") {
        auto lexer = CreateLexer("1e3..=2e4");

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "1e3", 0);

        CheckToken(lexer.NextToken(), TokenKind::DotDotEqual, "..=", 3);

        CheckToken(lexer.NextToken(), TokenKind::FloatingPointLiteral, "2e4", 6);

        CheckEOF(lexer.NextToken(), 9);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE("Malformed numeric exponents") {
        struct TestCase {
            const char* source;
            DiagnosticID diagnostic;
            std::uint32_t offset;
            std::uint32_t length;
        };

        constexpr TestCase cases[] = {
            {"1e", DiagnosticID::MissingExponentDigits, 1, 1},
            {"1E", DiagnosticID::MissingExponentDigits, 1, 1},
            {"1e+", DiagnosticID::MissingExponentDigits, 1, 2},
            {"1e-", DiagnosticID::MissingExponentDigits, 1, 2},
            {"1.5E-", DiagnosticID::MissingExponentDigits, 3, 2},
            {"1efoo", DiagnosticID::MissingExponentDigits, 1, 1},
            {"1e+foo", DiagnosticID::MissingExponentDigits, 1, 2},

            {"1e_", DiagnosticID::InvalidNumericSeparator, 2, 1},
            {"1e_10", DiagnosticID::InvalidNumericSeparator, 2, 1},
            {"1e+_10", DiagnosticID::InvalidNumericSeparator, 3, 1},
            {"1e10_", DiagnosticID::InvalidNumericSeparator, 4, 1},
            {"1e1__0", DiagnosticID::InvalidNumericSeparator, 3, 1},
            {"1__0e+", DiagnosticID::InvalidNumericSeparator, 1, 1},
            {"1.2_e3", DiagnosticID::InvalidNumericSeparator, 3, 1},
            {"1__0.2e_3", DiagnosticID::InvalidNumericSeparator, 1, 1},
        };

        for (const auto& test : cases) {
            CAPTURE(test.source);

            LexerFixture fixture;

            const std::string source = test.source;

            auto lexer = fixture.CreateLexer(source);

            fixture.CheckToken(lexer.NextToken(), TokenKind::Invalid, source, 0);

            fixture.CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

            const auto errors = fixture.diagnostics.GetDiagnostics();

            REQUIRE(errors.size() == 1);

            CHECK(errors[0].GetID() == test.diagnostic);
            CHECK(errors[0].GetLocation().GetOffset() == test.offset);

            const auto& primary = errors[0].GetPrimaryLabel();

            REQUIRE(primary.has_value());

            CHECK(primary->range.GetBegin().GetOffset() == test.offset);
            CHECK(primary->range.GetLength() == test.length);
        }
    }

    TEST_CASE_FIXTURE(LexerFixture, "Malformed exponents consume only one sign") {
        auto lexer = CreateLexer("1.5e--2");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "1.5e-", 0);
        CheckToken(lexer.NextToken(), TokenKind::Minus, "-", 5);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "2", 6);

        CheckEOF(lexer.NextToken(), 7);

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::MissingExponentDigits);
        CHECK(errors[0].GetLocation().GetOffset() == 3);
    }

    TEST_CASE("Numeric literals reject unsupported suffixes") {
        struct TestCase {
            const char* source;
            std::uint32_t offset;
            std::uint32_t length;
        };

        constexpr TestCase cases[] = {
            {"42u64", 2, 3},
            {"100int32", 3, 5},
            {"123abc", 3, 3},
            {"0foo", 1, 3},
            {"42ms", 2, 2},
            {"1_000u32", 5, 3},

            {"5.0f", 3, 1},
            {"3.14f64", 4, 3},
            {"1.25float32", 4, 7},

            {"1e3f32", 3, 3},
            {"1.5e-2f64", 6, 3},
            {"1e2e3", 3, 2},

            {"0b101u8", 5, 2},
            {"0o755u16", 5, 3},
            {"0xFFu32", 4, 3},
            {"0xDEAD_BEEFu64", 11, 3},

            {"42some_type", 2, 9},
            {"123abc123", 3, 6},
        };

        for (const auto& test : cases) {
            CAPTURE(test.source);

            LexerFixture fixture;

            const std::string source = test.source;

            auto lexer = fixture.CreateLexer(source);

            fixture.CheckToken(lexer.NextToken(), TokenKind::Invalid, source, 0);

            fixture.CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()));

            const auto errors = fixture.diagnostics.GetDiagnostics();

            REQUIRE(errors.size() == 1);

            CHECK(errors[0].GetID() == DiagnosticID::UnsupportedNumericSuffix);
            CHECK(errors[0].GetLocation().GetOffset() == test.offset);

            const auto& primary = errors[0].GetPrimaryLabel();

            REQUIRE(primary.has_value());

            CHECK(primary->range.GetBegin().GetOffset() == test.offset);
            CHECK(primary->range.GetLength() == test.length);
        }
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unsupported suffixes preserve operators") {
        auto lexer = CreateLexer("42u64+10");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "42u64", 0);
        CheckToken(lexer.NextToken(), TokenKind::Plus, "+", 5);
        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "10", 6);

        CheckEOF(lexer.NextToken(), 8);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unsupported suffixes preserve member access") {
        auto lexer = CreateLexer("42u64.value");

        CheckToken(lexer.NextToken(), TokenKind::Invalid, "42u64", 0);
        CheckToken(lexer.NextToken(), TokenKind::Dot, ".", 5);
        CheckToken(lexer.NextToken(), TokenKind::Identifier, "value", 6);

        CheckEOF(lexer.NextToken(), 11);

        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Whitespace separates numbers and identifiers") {
        auto lexer = CreateLexer("42 abc");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "42", 0);

        CheckToken(lexer.NextToken(), TokenKind::Identifier, "abc", 3, TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 6);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Valid hexadecimal digits take precedence over suffixes") {
        auto lexer = CreateLexer("0xFFf32 0xDEADbeef");

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "0xFFf32", 0);

        CheckToken(lexer.NextToken(), TokenKind::IntegerLiteral, "0xDEADbeef", 8,
            TokenFlags::LeadingSpace);

        CheckEOF(lexer.NextToken(), 18);

        CHECK_FALSE(diagnostics.HasErrors());
    }
}

} // namespace Moshiro

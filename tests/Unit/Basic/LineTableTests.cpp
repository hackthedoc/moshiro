#include "Moshiro/Basic/LineTable.hpp"
#include "Moshiro/Basic/SourceBuffer.hpp"
#include "Moshiro/Basic/SourcePosition.hpp"

#include <doctest/doctest.h>

namespace Moshiro {

TEST_SUITE("Basic.LineTable") {
    TEST_CASE("Empty source contains one line") {
        auto buffer = SourceBuffer::FromMemory("");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        CHECK(table.GetLineCount() == 1);
        CHECK(table.GetLineStart(1) == 0);

        auto position = table.GetPosition(0);

        REQUIRE(position.has_value());

        CHECK(position->line == 1);
        CHECK(position->column == 1);
    }

    TEST_CASE("Single line positions are resolved correctly") {
        auto buffer = SourceBuffer::FromMemory("Hello");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        CHECK(table.GetLineCount() == 1);

        auto position = table.GetPosition(3);

        REQUIRE(position.has_value());

        CHECK(position->line == 1);
        CHECK(position->column == 4);
    }

    TEST_CASE("LF line endings are recognized") {
        auto buffer = SourceBuffer::FromMemory("abc\ndef\nghi");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        CHECK(table.GetLineCount() == 3);
        CHECK(table.GetLineStart(1) == 0);
        CHECK(table.GetLineStart(2) == 4);
        CHECK(table.GetLineStart(3) == 8);
    }

    TEST_CASE("CRLF line endings are recognized") {
        auto buffer = SourceBuffer::FromMemory("abc\r\ndef\r\nghi");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        CHECK(table.GetLineCount() == 3);
        CHECK(table.GetLineStart(1) == 0);
        CHECK(table.GetLineStart(2) == 5);
        CHECK(table.GetLineStart(3) == 10);
    }

    TEST_CASE("Mixed line endings are recognized") {
        auto buffer = SourceBuffer::FromMemory("a\r\nb\nc");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        CHECK(table.GetLineCount() == 3);
        CHECK(table.GetLineStart(2) == 3);
        CHECK(table.GetLineStart(3) == 5);
    }

    TEST_CASE("Consecutive line endings preserve empty lines") {
        auto buffer = SourceBuffer::FromMemory("a\n\n\nb");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        CHECK(table.GetLineCount() == 4);
        CHECK(table.GetLineStart(2) == 2);
        CHECK(table.GetLineStart(3) == 3);
        CHECK(table.GetLineStart(4) == 4);
    }

    TEST_CASE("Trailing newline introduces an empty final line") {
        auto buffer = SourceBuffer::FromMemory("Hello\n");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        CHECK(table.GetLineCount() == 2);

        auto position = table.GetPosition(6);

        REQUIRE(position.has_value());

        CHECK(position->line == 2);
        CHECK(position->column == 1);
    }

    TEST_CASE("EOF without trailing newline is valid") {
        auto buffer = SourceBuffer::FromMemory("Hello");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        auto position = table.GetPosition(5);

        REQUIRE(position.has_value());

        CHECK(position->line == 1);
        CHECK(position->column == 6);
    }

    TEST_CASE("Offsets beyond EOF are rejected") {
        auto buffer = SourceBuffer::FromMemory("Hello");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        CHECK_FALSE(table.GetPosition(6).has_value());
    }

    TEST_CASE("Invalid line numbers are rejected") {
        auto buffer = SourceBuffer::FromMemory("Hello");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        CHECK_FALSE(table.GetLineStart(0).has_value());
        CHECK_FALSE(table.GetLineStart(2).has_value());
    }

    TEST_CASE("Exact line boundaries resolve to the following line") {
        auto buffer = SourceBuffer::FromMemory("abc\ndef");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        auto position = table.GetPosition(4);

        REQUIRE(position.has_value());

        CHECK(position->line == 2);
        CHECK(position->column == 1);
    }

    TEST_CASE("Columns use byte offsets for UTF-8 content") {
        auto buffer = SourceBuffer::FromMemory("\xC3\xA9"
                                               "x");

        REQUIRE(buffer.has_value());

        LineTable table{*buffer};

        auto position = table.GetPosition(2);

        REQUIRE(position.has_value());

        CHECK(position->line == 1);
        CHECK(position->column == 3);
    }
}

} // namespace Moshiro

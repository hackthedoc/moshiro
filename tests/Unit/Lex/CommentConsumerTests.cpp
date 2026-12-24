#include <Moshiro/Lex/Comment.hpp>
#include <Moshiro/Lex/CommentConsumer.hpp>

#include "LexerFixture.hpp"
#include "Moshiro/Basic/UTF8.hpp"

#include <doctest/doctest.h>
#include <vector>

namespace Moshiro {
namespace {

class CollectingCommentConsumer final : public CommentConsumer {
public:
    void Consume(const Comment& comment) override {
        comments.push_back(comment);
    }

    std::vector<Comment> comments;
};

} // namespace

TEST_SUITE("Lex.CommentConsumer") {
    TEST_CASE_FIXTURE(LexerFixture, "Consumer receives all comment categories") {
        CollectingCommentConsumer consumer;

        const std::string source = "// Ordinary line\n"
                                   "/// Documentation line\n"
                                   "/* Ordinary block */\n"
                                   "/** Documentation block */";

        auto lexer = CreateLexer(source, &consumer);

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()), flags);

        REQUIRE(consumer.comments.size() == 4);

        CHECK(consumer.comments[0].kind == CommentKind::Line);
        CHECK(consumer.comments[1].kind == CommentKind::DocumentationLine);
        CHECK(consumer.comments[2].kind == CommentKind::Block);
        CHECK(consumer.comments[3].kind == CommentKind::DocumentationBlock);

        CHECK_FALSE(consumer.comments[0].IsDocumentation());
        CHECK(consumer.comments[1].IsDocumentation());
        CHECK_FALSE(consumer.comments[2].IsDocumentation());
        CHECK(consumer.comments[3].IsDocumentation());

        const auto first = sources.GetText(consumer.comments[0].range);
        const auto second = sources.GetText(consumer.comments[1].range);
        const auto third = sources.GetText(consumer.comments[2].range);
        const auto fourth = sources.GetText(consumer.comments[3].range);

        REQUIRE(first.has_value());
        REQUIRE(second.has_value());
        REQUIRE(third.has_value());
        REQUIRE(fourth.has_value());

        CHECK(*first == "// Ordinary line");
        CHECK(*second == "/// Documentation line");
        CHECK(*third == "/* Ordinary block */");
        CHECK(*fourth == "/** Documentation block */");

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Exactly three slashes introduce line documentation") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("// Ordinary\n"
                                 "/// Documentation\n"
                                 "//// Ordinary\n"
                                 "///// Ordinary\n",
            &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());
        REQUIRE(consumer.comments.size() == 4);

        CHECK(consumer.comments[0].kind == CommentKind::Line);
        CHECK(consumer.comments[1].kind == CommentKind::DocumentationLine);
        CHECK(consumer.comments[2].kind == CommentKind::Line);
        CHECK(consumer.comments[3].kind == CommentKind::Line);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Empty documentation lines retain their classification") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("///", &consumer);

        CheckEOF(lexer.NextToken(), 3, TokenFlags::LeadingSpace);

        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.kind == CommentKind::DocumentationLine);
        CHECK(comment.IsDocumentation());
        CHECK(comment.IsLine());
        CHECK_FALSE(comment.IsBlock());

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Decorative slash sequences are ordinary comments") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("////////////////", &consumer);

        CheckEOF(lexer.NextToken(), 16, TokenFlags::LeadingSpace);

        REQUIRE(consumer.comments.size() == 1);

        CHECK(consumer.comments.front().kind == CommentKind::Line);
        CHECK_FALSE(consumer.comments.front().IsDocumentation());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block documentation requires exactly two initial asterisks") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("/* Ordinary */"
                                 "/** Documentation */"
                                 "/*** Ordinary */"
                                 "/**** Ordinary */",
            &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());
        REQUIRE(consumer.comments.size() == 4);

        CHECK(consumer.comments[0].kind == CommentKind::Block);
        CHECK(consumer.comments[1].kind == CommentKind::DocumentationBlock);
        CHECK(consumer.comments[2].kind == CommentKind::Block);
        CHECK(consumer.comments[3].kind == CommentKind::Block);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Empty block comments are ordinary comments") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("/**/", &consumer);

        CheckEOF(lexer.NextToken(), 4, TokenFlags::LeadingSpace);

        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.kind == CommentKind::Block);
        CHECK(comment.IsBlock());
        CHECK_FALSE(comment.IsLine());
        CHECK_FALSE(comment.IsDocumentation());
    }

    TEST_CASE_FIXTURE(
        LexerFixture, "Whitespace-only documentation blocks retain their classification") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("/** */", &consumer);

        CheckEOF(lexer.NextToken(), 6, TokenFlags::LeadingSpace);

        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.kind == CommentKind::DocumentationBlock);
        CHECK(comment.IsDocumentation());
        CHECK(comment.IsBlock());
        CHECK_FALSE(comment.IsLine());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line comment ranges exclude leading whitespace and LF") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("  /// Hello\n", &consumer);

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 12, flags);

        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.range.GetBegin().GetOffset() == 2);
        CHECK(comment.range.GetEnd().GetOffset() == 11);
        CHECK(comment.range.GetLength() == 9);

        const auto text = sources.GetText(comment.range);

        REQUIRE(text.has_value());
        CHECK(*text == "/// Hello");
    }

    TEST_CASE_FIXTURE(LexerFixture, "Line comment ranges exclude CRLF") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("/// Hello\r\n", &consumer);

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), 11, flags);

        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.range.GetBegin().GetOffset() == 0);
        CHECK(comment.range.GetEnd().GetOffset() == 9);
        CHECK(comment.range.GetLength() == 9);

        const auto text = sources.GetText(comment.range);

        REQUIRE(text.has_value());
        CHECK(*text == "/// Hello");
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comment ranges include both delimiters") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("  /** Hello */  ", &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());
        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.range.GetBegin().GetOffset() == 2);
        CHECK(comment.range.GetLength() == 12);
        CHECK(comment.range.GetEnd().GetOffset() == 14);

        const auto text = sources.GetText(comment.range);

        REQUIRE(text.has_value());
        CHECK(*text == "/** Hello */");
    }

    TEST_CASE_FIXTURE(LexerFixture, "Block comments preserve physical line endings") {
        CollectingCommentConsumer consumer;

        const std::string source = "/**\r\nHello\nWorld\r\n*/";

        auto lexer = CreateLexer(source, &consumer);

        constexpr auto flags = TokenFlags::LeadingSpace | TokenFlags::LeadingNewline;

        CheckEOF(lexer.NextToken(), static_cast<std::uint32_t>(source.size()), flags);

        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.kind == CommentKind::DocumentationBlock);
        CHECK(comment.range.GetLength() == source.size());

        const auto text = sources.GetText(comment.range);

        REQUIRE(text.has_value());
        CHECK(*text == source);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unicode comment ranges use byte offsets") {
        CollectingCommentConsumer consumer;

        const std::string source = "/// \xF0\x9F\x8D\x84";

        auto lexer = CreateLexer(source, &consumer);

        CheckEOF(lexer.NextToken(), 8, TokenFlags::LeadingSpace);

        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.range.GetLength() == 8);
        CHECK(comment.range.GetEnd().GetOffset() == 8);

        const auto text = sources.GetText(comment.range);

        REQUIRE(text.has_value());
        CHECK(*text == source);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Initial BOM is excluded from comment ranges") {
        CollectingCommentConsumer consumer;

        const std::string source = std::string{UTF8::BOM} + "/// Hello";

        auto lexer = CreateLexer(source, &consumer);

        CheckEOF(lexer.NextToken(), 12, TokenFlags::LeadingSpace);

        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.range.GetBegin().GetOffset() == 3);
        CHECK(comment.range.GetLength() == 9);

        const auto text = sources.GetText(comment.range);

        REQUIRE(text.has_value());
        CHECK(*text == "/// Hello");
    }
    TEST_CASE_FIXTURE(LexerFixture, "Nested documentation remains inside ordinary block comments") {
        CollectingCommentConsumer consumer;

        const std::string source = "/* Outer /** Documentation */ Outer */";

        auto lexer = CreateLexer(source, &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());
        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.kind == CommentKind::Block);
        CHECK_FALSE(comment.IsDocumentation());

        const auto text = sources.GetText(comment.range);

        REQUIRE(text.has_value());
        CHECK(*text == source);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Nested ordinary comments preserve outer documentation") {
        CollectingCommentConsumer consumer;

        const std::string source = "/** Outer /* Inner */ Outer */";

        auto lexer = CreateLexer(source, &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());
        REQUIRE(consumer.comments.size() == 1);

        const auto& comment = consumer.comments.front();

        CHECK(comment.kind == CommentKind::DocumentationBlock);
        CHECK(comment.IsDocumentation());

        const auto text = sources.GetText(comment.range);

        REQUIRE(text.has_value());
        CHECK(*text == source);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Documentation lines inside block comments remain inactive") {
        CollectingCommentConsumer consumer;

        const std::string source = "/*\n/// Hidden documentation\n*/";

        auto lexer = CreateLexer(source, &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());
        REQUIRE(consumer.comments.size() == 1);

        CHECK(consumer.comments.front().kind == CommentKind::Block);

        CHECK_FALSE(diagnostics.HasErrors());
    }

    TEST_CASE_FIXTURE(LexerFixture, "Nested documentation blocks produce one outer comment") {
        CollectingCommentConsumer consumer;

        const std::string source = "/** Outer /** Inner */ Outer */";

        auto lexer = CreateLexer(source, &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());
        REQUIRE(consumer.comments.size() == 1);

        CHECK(consumer.comments.front().kind == CommentKind::DocumentationBlock);
        CHECK(consumer.comments.front().range.GetLength() == source.size());

        CHECK_FALSE(diagnostics.HasErrors());
    }
    TEST_CASE_FIXTURE(LexerFixture, "Comment collection is performed on demand") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("/// First\n#\n/// Second\n#", &consumer);

        CHECK(consumer.comments.empty());

        const Token first = lexer.NextToken();

        REQUIRE(first.Is(TokenKind::Invalid));
        REQUIRE(consumer.comments.size() == 1);

        const Token second = lexer.NextToken();

        REQUIRE(second.Is(TokenKind::Invalid));
        REQUIRE(consumer.comments.size() == 2);

        const Token eof = lexer.NextToken();

        CHECK(eof.IsEOF());
        CHECK(consumer.comments.size() == 2);

        CHECK(diagnostics.GetErrorCount() == 2);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Consecutive documentation lines remain separate comments") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("/// First\n"
                                 "/// Second\n"
                                 "/// Third\n",
            &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());
        REQUIRE(consumer.comments.size() == 3);

        for (const auto& comment : consumer.comments) {
            CHECK(comment.kind == CommentKind::DocumentationLine);
        }

        CHECK(sources.GetText(consumer.comments[0].range) == "/// First");
        CHECK(sources.GetText(consumer.comments[1].range) == "/// Second");
        CHECK(sources.GetText(consumer.comments[2].range) == "/// Third");
    }

    TEST_CASE_FIXTURE(LexerFixture, "Comment ranges are ordered and non-overlapping") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("// First\n"
                                 "/** Second */"
                                 "/* Third */\n"
                                 "/// Fourth",
            &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());
        REQUIRE(consumer.comments.size() == 4);

        for (std::size_t i = 1; i < consumer.comments.size(); ++i) {
            const auto& previous = consumer.comments[i - 1];
            const auto& current = consumer.comments[i];

            CAPTURE(i);

            CHECK(previous.range.GetEnd().GetOffset() <= current.range.GetBegin().GetOffset());

            CHECK_FALSE(previous.range.Overlaps(current.range));
        }
    }

    TEST_CASE_FIXTURE(LexerFixture, "Repeated EOF does not duplicate comment callbacks") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("/// Documentation", &consumer);

        const Token first = lexer.NextToken();

        REQUIRE(first.IsEOF());
        REQUIRE(consumer.comments.size() == 1);

        for (int i = 0; i < 10; ++i) {
            CAPTURE(i);

            const Token eof = lexer.NextToken();

            CHECK(eof == first);
            CHECK(consumer.comments.size() == 1);
        }
    }

    TEST_CASE_FIXTURE(LexerFixture, "Collected comments remain usable after lexer destruction") {
        CollectingCommentConsumer consumer;

        {
            auto lexer = CreateLexer("/// Documentation", &consumer);

            const Token eof = lexer.NextToken();

            REQUIRE(eof.IsEOF());
        }

        REQUIRE(consumer.comments.size() == 1);

        const auto text = sources.GetText(consumer.comments.front().range);

        REQUIRE(text.has_value());

        CHECK(*text == "/// Documentation");
    }
    TEST_CASE_FIXTURE(LexerFixture, "Unterminated comments are omitted from collection") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("/* Unfinished", &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());

        CHECK(consumer.comments.empty());
        CHECK(diagnostics.GetErrorCount() == 1);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Unterminated documentation is omitted from collection") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("/** Unfinished", &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());

        CHECK(consumer.comments.empty());

        const auto errors = diagnostics.GetDiagnostics();

        REQUIRE(errors.size() == 1);

        CHECK(errors[0].GetID() == DiagnosticID::UnterminatedBlockComment);
    }

    TEST_CASE_FIXTURE(LexerFixture, "Completed comments survive subsequent malformed comments") {
        CollectingCommentConsumer consumer;

        auto lexer = CreateLexer("/// Valid\n"
                                 "/* Unfinished",
            &consumer);

        const Token eof = lexer.NextToken();

        REQUIRE(eof.IsEOF());
        REQUIRE(consumer.comments.size() == 1);

        CHECK(consumer.comments.front().kind == CommentKind::DocumentationLine);
        CHECK(sources.GetText(consumer.comments.front().range) == "/// Valid");

        CHECK(diagnostics.GetErrorCount() == 1);
    }
    TEST_CASE_FIXTURE(LexerFixture, "Comment collection preserves token production") {
        CollectingCommentConsumer consumer;

        const std::string source = "/// Documentation\n"
                                   "# /* Comment */ #\n"
                                   "/** Block documentation */\n"
                                   "# // Trailing comment";

        const auto file = loader.LoadMemory("main.mosh", source);

        REQUIRE(file.has_value());

        DiagnosticEngine otherDiagnostics;

        Lexer ordinary{sources, *file, diagnostics};
        Lexer collecting{sources, *file, otherDiagnostics, &consumer};

        std::size_t tokenCount = 0;

        while (true) {
            const Token first = ordinary.NextToken();
            const Token second = collecting.NextToken();

            REQUIRE(first == second);

            CHECK(ordinary.GetOffset() == collecting.GetOffset());

            ++tokenCount;

            REQUIRE(tokenCount <= source.size() + 1);

            if (first.IsEOF()) {
                break;
            }
        }

        CHECK(tokenCount == 4);
        CHECK(consumer.comments.size() == 4);

        const auto firstErrors = diagnostics.GetDiagnostics();
        const auto secondErrors = otherDiagnostics.GetDiagnostics();

        REQUIRE(firstErrors.size() == secondErrors.size());
        REQUIRE(firstErrors.size() == 3);

        for (std::size_t i = 0; i < firstErrors.size(); ++i) {
            CAPTURE(i);

            CHECK(firstErrors[i].GetID() == secondErrors[i].GetID());

            CHECK(firstErrors[i].GetLocation() == secondErrors[i].GetLocation());
        }
    }
    TEST_CASE_FIXTURE(LexerFixture, "A consumer can collect comments from multiple source files") {
        CollectingCommentConsumer consumer;

        const auto firstFile = loader.LoadMemory("first.mosh", "/// First");

        const auto secondFile = loader.LoadMemory("second.mosh", "/// Second");

        REQUIRE(firstFile.has_value());
        REQUIRE(secondFile.has_value());

        Lexer firstLexer{sources, *firstFile, diagnostics, &consumer};
        Lexer secondLexer{sources, *secondFile, diagnostics, &consumer};

        const Token firstEOF = firstLexer.NextToken();
        const Token secondEOF = secondLexer.NextToken();

        REQUIRE(firstEOF.IsEOF());
        REQUIRE(secondEOF.IsEOF());

        REQUIRE(consumer.comments.size() == 2);

        const auto& first = consumer.comments[0];
        const auto& second = consumer.comments[1];

        CHECK(first.range.GetFileID() == *firstFile);
        CHECK(second.range.GetFileID() == *secondFile);

        CHECK(first.range.GetFileID() != second.range.GetFileID());

        CHECK(sources.GetText(first.range) == "/// First");
        CHECK(sources.GetText(second.range) == "/// Second");

        CHECK_FALSE(diagnostics.HasErrors());
    }
}

} // namespace Moshiro

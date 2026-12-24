#include <Moshiro/Lex/KeywordLookup.hpp>
#include <Moshiro/Lex/TokenKind.hpp>

#include <array>
#include <doctest/doctest.h>
#include <string>
#include <string_view>

namespace Moshiro {
namespace {

struct ExpectedKeyword {
    std::string_view spelling;
    TokenKind kind;
};

constexpr auto ExpectedKeywords = std::array{
    ExpectedKeyword{"abstract", TokenKind::KwAbstract},
    ExpectedKeyword{"as", TokenKind::KwAs},
    ExpectedKeyword{"base", TokenKind::KwBase},
    ExpectedKeyword{"break", TokenKind::KwBreak},
    ExpectedKeyword{"catch", TokenKind::KwCatch},
    ExpectedKeyword{"const", TokenKind::KwConst},
    ExpectedKeyword{"continue", TokenKind::KwContinue},
    ExpectedKeyword{"else", TokenKind::KwElse},
    ExpectedKeyword{"enum", TokenKind::KwEnum},
    ExpectedKeyword{"export", TokenKind::KwExport},
    ExpectedKeyword{"extern", TokenKind::KwExtern},
    ExpectedKeyword{"false", TokenKind::KwFalse},
    ExpectedKeyword{"final", TokenKind::KwFinal},
    ExpectedKeyword{"for", TokenKind::KwFor},
    ExpectedKeyword{"if", TokenKind::KwIf},
    ExpectedKeyword{"in", TokenKind::KwIn},
    ExpectedKeyword{"interface", TokenKind::KwInterface},
    ExpectedKeyword{"is", TokenKind::KwIs},
    ExpectedKeyword{"loop", TokenKind::KwLoop},
    ExpectedKeyword{"match", TokenKind::KwMatch},
    ExpectedKeyword{"move", TokenKind::KwMove},
    ExpectedKeyword{"null", TokenKind::KwNull},
    ExpectedKeyword{"operator", TokenKind::KwOperator},
    ExpectedKeyword{"override", TokenKind::KwOverride},
    ExpectedKeyword{"private", TokenKind::KwPrivate},
    ExpectedKeyword{"protected", TokenKind::KwProtected},
    ExpectedKeyword{"public", TokenKind::KwPublic},
    ExpectedKeyword{"return", TokenKind::KwReturn},
    ExpectedKeyword{"self", TokenKind::KwSelf},
    ExpectedKeyword{"static", TokenKind::KwStatic},
    ExpectedKeyword{"struct", TokenKind::KwStruct},
    ExpectedKeyword{"true", TokenKind::KwTrue},
    ExpectedKeyword{"try", TokenKind::KwTry},
    ExpectedKeyword{"type", TokenKind::KwType},
    ExpectedKeyword{"union", TokenKind::KwUnion},
    ExpectedKeyword{"unsafe", TokenKind::KwUnsafe},
    ExpectedKeyword{"use", TokenKind::KwUse},
    ExpectedKeyword{"virtual", TokenKind::KwVirtual},
    ExpectedKeyword{"where", TokenKind::KwWhere},
    ExpectedKeyword{"while", TokenKind::KwWhile},
};

constexpr auto KeywordKinds = std::array{
#define MOSHIRO_KEYWORD(Name, Spelling) TokenKind::Kw##Name,
#include <Moshiro/Lex/TokenKinds.def>
};

} // namespace

TEST_SUITE("Lex.KeywordLookup") {
    TEST_CASE("Keyword inventory matches the language specification") {
        CHECK(ExpectedKeywords.size() == 40);
        CHECK(KeywordKinds.size() == ExpectedKeywords.size());
    }

    TEST_CASE("Every reserved keyword is recognized") {
        for (const auto& keyword : ExpectedKeywords) {
            CAPTURE(keyword.spelling);

            const auto kind = LookupKeyword(keyword.spelling);

            CHECK(kind == keyword.kind);
            CHECK(IsKeyword(kind));
        }
    }

    TEST_CASE("Keyword metadata round trips through lookup") {
        for (const auto kind : KeywordKinds) {
            const auto spelling = GetTokenSpelling(kind);

            CAPTURE(spelling);

            REQUIRE_FALSE(spelling.empty());

            CHECK(LookupKeyword(spelling) == kind);
        }
    }

    TEST_CASE("Empty input returns an identifier") {
        CHECK(LookupKeyword("") == TokenKind::Identifier);
        CHECK(LookupKeyword(std::string_view{}) == TokenKind::Identifier);
    }

    TEST_CASE("Single-character words are identifiers") {
        for (char c = 'a'; c <= 'z'; ++c) {
            CAPTURE(c);

            const std::string word(1, c);

            CHECK(LookupKeyword(word) == TokenKind::Identifier);
        }

        for (char c = 'A'; c <= 'Z'; ++c) {
            CAPTURE(c);

            const std::string word(1, c);

            CHECK(LookupKeyword(word) == TokenKind::Identifier);
        }
    }

    TEST_CASE("Ordinary identifiers remain identifiers") {
        CHECK(LookupKeyword("health") == TokenKind::Identifier);
        CHECK(LookupKeyword("damage") == TokenKind::Identifier);
        CHECK(LookupKeyword("player") == TokenKind::Identifier);
        CHECK(LookupKeyword("playerName") == TokenKind::Identifier);
        CHECK(LookupKeyword("GetHealth") == TokenKind::Identifier);
        CHECK(LookupKeyword("GPUDevice") == TokenKind::Identifier);
        CHECK(LookupKeyword("entity42") == TokenKind::Identifier);
        CHECK(LookupKeyword("_internal") == TokenKind::Identifier);
        CHECK(LookupKeyword("temporary_") == TokenKind::Identifier);
        CHECK(LookupKeyword("__") == TokenKind::Identifier);
    }

    TEST_CASE("Keyword recognition is case-sensitive") {
        CHECK(LookupKeyword("Return") == TokenKind::Identifier);
        CHECK(LookupKeyword("RETURN") == TokenKind::Identifier);
        CHECK(LookupKeyword("rEtUrN") == TokenKind::Identifier);

        CHECK(LookupKeyword("Struct") == TokenKind::Identifier);
        CHECK(LookupKeyword("STRUCT") == TokenKind::Identifier);

        CHECK(LookupKeyword("True") == TokenKind::Identifier);
        CHECK(LookupKeyword("FALSE") == TokenKind::Identifier);
        CHECK(LookupKeyword("Null") == TokenKind::Identifier);
    }

    TEST_CASE("Changing any keyword letter to uppercase prevents recognition") {
        for (const auto& keyword : ExpectedKeywords) {
            for (std::size_t i = 0; i < keyword.spelling.size(); ++i) {
                std::string word{keyword.spelling};

                word[i] = static_cast<char>(word[i] - 'a' + 'A');

                CAPTURE(keyword.spelling);
                CAPTURE(word);
                CAPTURE(i);

                CHECK(LookupKeyword(word) == TokenKind::Identifier);
            }
        }
    }

    TEST_CASE("Keyword prefixes do not classify longer identifiers") {
        CHECK(LookupKeyword("returnValue") == TokenKind::Identifier);
        CHECK(LookupKeyword("ifReady") == TokenKind::Identifier);
        CHECK(LookupKeyword("interfaceName") == TokenKind::Identifier);
        CHECK(LookupKeyword("structural") == TokenKind::Identifier);
        CHECK(LookupKeyword("constant") == TokenKind::Identifier);
        CHECK(LookupKeyword("matching") == TokenKind::Identifier);
        CHECK(LookupKeyword("xorMask") == TokenKind::Identifier);
        CHECK(LookupKeyword("nullPointer") == TokenKind::Identifier);
    }

    TEST_CASE("Keyword suffixes do not classify longer identifiers") {
        CHECK(LookupKeyword("myreturn") == TokenKind::Identifier);
        CHECK(LookupKeyword("newstruct") == TokenKind::Identifier);
        CHECK(LookupKeyword("isnull") == TokenKind::Identifier);
        CHECK(LookupKeyword("canmove") == TokenKind::Identifier);
        CHECK(LookupKeyword("bitxor") == TokenKind::Identifier);
    }

    TEST_CASE("Appending identifier characters prevents keyword recognition") {
        for (const auto& keyword : ExpectedKeywords) {
            const std::string word{keyword.spelling};

            CAPTURE(word);

            CHECK(LookupKeyword(word + "_") == TokenKind::Identifier);
            CHECK(LookupKeyword(word + "0") == TokenKind::Identifier);
            CHECK(LookupKeyword(word + "42") == TokenKind::Identifier);
            CHECK(LookupKeyword(word + "Value") == TokenKind::Identifier);
        }
    }

    TEST_CASE("Prepending underscores prevents keyword recognition") {
        for (const auto& keyword : ExpectedKeywords) {
            const std::string word{keyword.spelling};

            CAPTURE(word);

            CHECK(LookupKeyword("_" + word) == TokenKind::Identifier);
            CHECK(LookupKeyword("__" + word) == TokenKind::Identifier);
        }
    }

    TEST_CASE("Keywords sharing prefixes are distinguished") {
        CHECK(LookupKeyword("in") == TokenKind::KwIn);
        CHECK(LookupKeyword("interface") == TokenKind::KwInterface);

        CHECK(LookupKeyword("is") == TokenKind::KwIs);
        CHECK(LookupKeyword("if") == TokenKind::KwIf);

        CHECK(LookupKeyword("extern") == TokenKind::KwExtern);
        CHECK(LookupKeyword("export") == TokenKind::KwExport);

        CHECK(LookupKeyword("static") == TokenKind::KwStatic);
        CHECK(LookupKeyword("struct") == TokenKind::KwStruct);
    }

    TEST_CASE("Near matches remain identifiers") {
        CHECK(LookupKeyword("returm") == TokenKind::Identifier);
        CHECK(LookupKeyword("struck") == TokenKind::Identifier);
        CHECK(LookupKeyword("statix") == TokenKind::Identifier);
        CHECK(LookupKeyword("interfaca") == TokenKind::Identifier);
        CHECK(LookupKeyword("protectex") == TokenKind::Identifier);
        CHECK(LookupKeyword("whila") == TokenKind::Identifier);
        CHECK(LookupKeyword("falsx") == TokenKind::Identifier);
        CHECK(LookupKeyword("xoz") == TokenKind::Identifier);
    }

    TEST_CASE("Keywords at minimum supported length are recognized") {
        CHECK(LookupKeyword("as") == TokenKind::KwAs);
        CHECK(LookupKeyword("if") == TokenKind::KwIf);
        CHECK(LookupKeyword("in") == TokenKind::KwIn);
        CHECK(LookupKeyword("is") == TokenKind::KwIs);

        CHECK(LookupKeyword("it") == TokenKind::Identifier);
        CHECK(LookupKeyword("id") == TokenKind::Identifier);
    }

    TEST_CASE("Keywords at maximum supported length are recognized") {
        CHECK(LookupKeyword("interface") == TokenKind::KwInterface);
        CHECK(LookupKeyword("protected") == TokenKind::KwProtected);

        CHECK(LookupKeyword("interfaceA") == TokenKind::Identifier);
        CHECK(LookupKeyword("protectedA") == TokenKind::Identifier);
    }

    TEST_CASE("Contextually reserved method names remain identifiers") {
        CHECK(LookupKeyword("Init") == TokenKind::Identifier);
        CHECK(LookupKeyword("Drop") == TokenKind::Identifier);
        CHECK(LookupKeyword("init") == TokenKind::Identifier);
        CHECK(LookupKeyword("drop") == TokenKind::Identifier);
    }

    TEST_CASE("Built-in type names remain identifiers") {
        CHECK(LookupKeyword("int") == TokenKind::Identifier);
        CHECK(LookupKeyword("uint") == TokenKind::Identifier);
        CHECK(LookupKeyword("int32") == TokenKind::Identifier);
        CHECK(LookupKeyword("uint64") == TokenKind::Identifier);
        CHECK(LookupKeyword("float") == TokenKind::Identifier);
        CHECK(LookupKeyword("float64") == TokenKind::Identifier);
        CHECK(LookupKeyword("double") == TokenKind::Identifier);
        CHECK(LookupKeyword("bool") == TokenKind::Identifier);
        CHECK(LookupKeyword("byte") == TokenKind::Identifier);
        CHECK(LookupKeyword("char") == TokenKind::Identifier);
        CHECK(LookupKeyword("string") == TokenKind::Identifier);
    }

    TEST_CASE("Boolean and null literals are reserved keywords") {
        CHECK(LookupKeyword("true") == TokenKind::KwTrue);
        CHECK(LookupKeyword("false") == TokenKind::KwFalse);
        CHECK(LookupKeyword("null") == TokenKind::KwNull);
    }

    TEST_CASE("Keyword operators are recognized") {
        CHECK(LookupKeyword("as") == TokenKind::KwAs);
        CHECK(LookupKeyword("is") == TokenKind::KwIs);
        CHECK(LookupKeyword("move") == TokenKind::KwMove);
    }

    TEST_CASE("Xor is available as an ordinary identifier") {
        CHECK(LookupKeyword("xor") == TokenKind::Identifier);
        CHECK(LookupKeyword("Xor") == TokenKind::Identifier);
        CHECK(LookupKeyword("XOR") == TokenKind::Identifier);
    }

    TEST_CASE("Discard classification is independent of keyword lookup") {
        CHECK(LookupKeyword("_") == TokenKind::Identifier);
        CHECK(LookupKeyword("_0") == TokenKind::Identifier);
        CHECK(LookupKeyword("_return") == TokenKind::Identifier);
    }

    TEST_CASE("Symbolic operators are outside keyword lookup") {
        CHECK(LookupKeyword("+") == TokenKind::Identifier);
        CHECK(LookupKeyword(":=") == TokenKind::Identifier);
        CHECK(LookupKeyword("==") == TokenKind::Identifier);
        CHECK(LookupKeyword("->") == TokenKind::Identifier);
        CHECK(LookupKeyword("xor=") == TokenKind::Identifier);
        CHECK(LookupKeyword("??") == TokenKind::Identifier);
    }

    TEST_CASE("Quoted identifier spellings do not match keywords") {
        CHECK(LookupKeyword(R"(@"return")") == TokenKind::Identifier);
        CHECK(LookupKeyword(R"(@"struct")") == TokenKind::Identifier);
        CHECK(LookupKeyword(R"(@"true")") == TokenKind::Identifier);
    }

    TEST_CASE("Lookup does not trim whitespace") {
        CHECK(LookupKeyword(" return") == TokenKind::Identifier);
        CHECK(LookupKeyword("return ") == TokenKind::Identifier);
        CHECK(LookupKeyword("\treturn") == TokenKind::Identifier);
        CHECK(LookupKeyword("return\n") == TokenKind::Identifier);
        CHECK(LookupKeyword("if\r\n") == TokenKind::Identifier);
    }

    TEST_CASE("Unicode byte sequences do not match keywords") {
        CHECK(LookupKeyword("\xC3\xA9") == TokenKind::Identifier);
        CHECK(LookupKeyword("\xF0\x9F\x8D\x84") == TokenKind::Identifier);
        CHECK(LookupKeyword("ret\xC3\xBCrn") == TokenKind::Identifier);
    }

    TEST_CASE("Lookup supports non-null-terminated string views") {
        constexpr std::array<char, 6> characters{'r', 'e', 't', 'u', 'r', 'n'};

        const std::string_view word{characters.data(), characters.size()};

        CHECK(LookupKeyword(word) == TokenKind::KwReturn);
    }

    TEST_CASE("Lookup respects string view boundaries") {
        constexpr std::string_view source = "prefixreturnSuffix";

        const auto word = source.substr(6, 6);

        REQUIRE(word == "return");

        CHECK(LookupKeyword(word) == TokenKind::KwReturn);
        CHECK(LookupKeyword(source) == TokenKind::Identifier);
    }

    TEST_CASE("Lookup does not stop at embedded null characters") {
        constexpr std::string_view word{"if\0x", 4};

        CHECK(LookupKeyword(word) == TokenKind::Identifier);

        constexpr std::string_view another{"return\0", 7};

        CHECK(LookupKeyword(another) == TokenKind::Identifier);
    }

    TEST_CASE("Very long identifiers are rejected safely") {
        const std::string word(100'000, 'a');

        CHECK(LookupKeyword(word) == TokenKind::Identifier);
    }

    TEST_CASE("Repeated keyword lookup remains deterministic") {
        for (int iteration = 0; iteration < 100; ++iteration) {
            for (const auto& keyword : ExpectedKeywords) {
                const auto kind = LookupKeyword(keyword.spelling);

                CHECK(kind == keyword.kind);
            }
        }
    }

    TEST_CASE("Keyword lookup is noexcept") {
        static_assert(noexcept(LookupKeyword("return")));
        static_assert(noexcept(LookupKeyword(std::string_view{})));
    }
}

} // namespace Moshiro

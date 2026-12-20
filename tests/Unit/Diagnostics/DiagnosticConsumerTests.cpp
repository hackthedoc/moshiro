#include <Moshiro/Diagnostics/DiagnosticConsumer.hpp>
#include <Moshiro/Diagnostics/DiagnosticEngine.hpp>

#include <cstddef>
#include <doctest/doctest.h>
#include <string>
#include <type_traits>
#include <vector>


namespace Moshiro {

namespace {

class RecordingConsumer final : public DiagnosticConsumer {
public:
    void Consume(const Diagnostic& diagnostic) override {
        ids.push_back(diagnostic.GetID());
        messages.emplace_back(diagnostic.GetMessage());
    }

    void Flush() override {
        ++flushCount;
    }

public:
    std::vector<DiagnosticID> ids;
    std::vector<std::string> messages;

    std::size_t flushCount = 0;
};

} // namespace

TEST_SUITE("Diagnostics.DiagnosticConsumer") {
    TEST_CASE("Consumer receives individual diagnostics") {
        RecordingConsumer consumer;

        Diagnostic diagnostic{DiagnosticID::InvalidUTF8};

        consumer.Consume(diagnostic);

        REQUIRE(consumer.ids.size() == 1);

        CHECK(consumer.ids.front() == DiagnosticID::InvalidUTF8);
    }

    TEST_CASE("Dispatching an empty engine flushes the consumer") {
        DiagnosticEngine engine;
        RecordingConsumer consumer;

        engine.Dispatch(consumer);

        CHECK(consumer.ids.empty());
        CHECK(consumer.flushCount == 1);
    }

    TEST_CASE("Consumer receives every emitted diagnostic") {
        DiagnosticEngine engine;
        RecordingConsumer consumer;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();
        engine.Report(DiagnosticID::UnexpectedCharacter).Emit();
        engine.Report(DiagnosticID::InvalidBinaryDigit).Emit();

        engine.Dispatch(consumer);

        CHECK(consumer.ids.size() == 3);
    }

    TEST_CASE("Dispatch preserves diagnostic order") {
        DiagnosticEngine engine;
        RecordingConsumer consumer;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();
        engine.Report(DiagnosticID::UnexpectedCharacter).Emit();
        engine.Report(DiagnosticID::InvalidBinaryDigit).Emit();

        engine.Dispatch(consumer);

        REQUIRE(consumer.ids.size() == 3);

        CHECK(consumer.ids[0] == DiagnosticID::InvalidUTF8);
        CHECK(consumer.ids[1] == DiagnosticID::UnexpectedCharacter);
        CHECK(consumer.ids[2] == DiagnosticID::InvalidBinaryDigit);
    }

    TEST_CASE("Dispatch preserves formatted diagnostic messages") {
        DiagnosticEngine engine;
        RecordingConsumer consumer;

        engine.Report(DiagnosticID::FileOpenFailed).Message("Cannot open '{}'", "main.mosh").Emit();

        engine.Dispatch(consumer);

        REQUIRE(consumer.messages.size() == 1);

        CHECK(consumer.messages.front() == "Cannot open 'main.mosh'");
    }

    TEST_CASE("Consumer is flushed exactly once per dispatch") {
        DiagnosticEngine engine;
        RecordingConsumer consumer;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();
        engine.Report(DiagnosticID::InvalidBinaryDigit).Emit();

        engine.Dispatch(consumer);

        CHECK(consumer.flushCount == 1);
    }

    TEST_CASE("Dispatch preserves engine contents") {
        DiagnosticEngine engine;
        RecordingConsumer consumer;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();

        engine.Dispatch(consumer);

        CHECK(engine.GetDiagnosticCount() == 1);
        CHECK(engine.GetErrorCount() == 1);
        CHECK(engine.HasErrors());
    }

    TEST_CASE("Multiple consumers receive identical diagnostics") {
        DiagnosticEngine engine;

        RecordingConsumer first;
        RecordingConsumer second;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();
        engine.Report(DiagnosticID::UnexpectedCharacter).Emit();

        engine.Dispatch(first);
        engine.Dispatch(second);

        CHECK(first.ids == second.ids);
        CHECK(first.messages == second.messages);
    }

    TEST_CASE("Repeated dispatch replays stored diagnostics") {
        DiagnosticEngine engine;
        RecordingConsumer consumer;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();

        engine.Dispatch(consumer);
        engine.Dispatch(consumer);

        CHECK(consumer.ids.size() == 2);
        CHECK(consumer.flushCount == 2);
    }

    TEST_CASE("Fatal diagnostics reach consumers") {
        DiagnosticEngine engine;
        RecordingConsumer consumer;

        engine.Report(DiagnosticID::TooManyFiles).Emit();

        engine.Dispatch(consumer);

        REQUIRE(consumer.ids.size() == 1);

        CHECK(consumer.ids.front() == DiagnosticID::TooManyFiles);
    }

    TEST_CASE("Automatically generated diagnostics reach consumers") {
        DiagnosticEngine engine{DiagnosticOptions{.errorLimit = 1}};

        RecordingConsumer consumer;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();

        engine.Dispatch(consumer);

        REQUIRE(consumer.ids.size() == 2);

        CHECK(consumer.ids[0] == DiagnosticID::InvalidUTF8);
        CHECK(consumer.ids[1] == DiagnosticID::TooManyErrors);
    }

    TEST_CASE("Clearing the engine prevents previous diagnostics from replaying") {
        DiagnosticEngine engine;
        RecordingConsumer consumer;

        engine.Report(DiagnosticID::InvalidUTF8).Emit();

        engine.Clear();
        engine.Dispatch(consumer);

        CHECK(consumer.ids.empty());
        CHECK(consumer.flushCount == 1);
    }
}

static_assert(std::is_abstract_v<DiagnosticConsumer>);
static_assert(std::has_virtual_destructor_v<DiagnosticConsumer>);

} // namespace Moshiro

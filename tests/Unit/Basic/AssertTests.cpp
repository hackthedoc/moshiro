#include <moshiro/Basic/Assert.hpp>

#include <doctest/doctest.h>

namespace Moshiro {

TEST_SUITE("Basic.Assert") {
    TEST_CASE("Successful assertion continues execution") {
        MOSHIRO_ASSERT(true);

        CHECK(true);
    }

    TEST_CASE("Successful assertion accepts a message") {
        MOSHIRO_ASSERT(true, "This assertion should succeed");

        CHECK(true);
    }

    TEST_CASE("Successful assertion accepts formatted arguments") {
        MOSHIRO_ASSERT(true, "Expected {} tokens", 42);

        CHECK(true);
    }

    TEST_CASE("Successful assertions do not evaluate message arguments") {
        int evaluations = 0;

        MOSHIRO_ASSERT(true, "Value {}", ++evaluations);

        CHECK(evaluations == 0);
    }

    TEST_CASE("Assertion condition follows build configuration") {
        int evaluations = 0;

        MOSHIRO_ASSERT(++evaluations == 1);

#if MOSHIRO_ENABLE_ASSERTS
        CHECK(evaluations == 1);
#else
        CHECK(evaluations == 0);
#endif
    }

    TEST_CASE("Assertions support explicit boolean conversions") {
        struct Condition {
            explicit operator bool() const noexcept {
                return true;
            }
        };

        MOSHIRO_ASSERT(Condition{});

        CHECK(true);
    }
}

} // namespace Moshiro


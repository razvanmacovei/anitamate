// Unit tests: the grind advice (display/core/GrindAdvisor.h). Host-side: pio test -e native -f test_grind_advisor.
#include <unity.h>

#include <display/core/GrindAdvisor.h>

void setUp() { /* no shared fixture state */ }
void tearDown() { /* no shared fixture state */ }

// Inside the window: no advice. Fast: finer (negative), slow: coarser, in dots of 0.2, never more than MAX_STEP.
void test_advice_direction_and_rounding() {
    GrindAdvisor a; // 10 s per dial number, 2 s per dot
    TEST_ASSERT_EQUAL_FLOAT(0, a.advise(27, 24, 31, 28));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.6f, a.advise(22, 24, 31, 28)); // 6 s short: 3 dots finer
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.4f, a.advise(32, 24, 31, 28));  // 4 s long: 2 dots coarser
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.2f, a.advise(23.9f, 24, 31, 24.2f)); // just outside: at least one dot
    TEST_ASSERT_EQUAL_FLOAT(-GrindAdvisor::MAX_STEP, a.advise(1, 24, 31, 28));
}

// A second shot of the same profile at another dial position teaches the seconds per number (EMA toward it).
void test_learns_from_a_pair() {
    GrindAdvisor a;
    const uint32_t p = GrindAdvisor::profileKey("adapt");
    a.record(7.4f, 20, p);
    TEST_ASSERT_EQUAL_FLOAT(GrindAdvisor::DEFAULT_SPU, a.secondsPerUnit()); // nothing to compare yet
    a.record(6.8f, 29, p); // 3 dots finer gave 9 s more: 15 s per number measured
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 10.0f + 0.5f * (15.0f - 10.0f), a.secondsPerUnit());
}

// Other profiles, the same position, or an absurd slope teach nothing.
void test_ignores_unrelated_shots() {
    GrindAdvisor a;
    a.record(12, 20, 1);
    a.record(10, 30, 2);   // another profile
    a.record(10.05f, 31, 2); // within MIN_DIFF of the previous one of its profile
    a.record(12, 20, 3);
    a.record(11, 80, 3);   // 60 s per number: not believable
    TEST_ASSERT_EQUAL_FLOAT(GrindAdvisor::DEFAULT_SPU, a.secondsPerUnit());
}

// The history survives a save and load, keeps at most HISTORY shots, oldest dropped first; reset forgets.
void test_save_load_and_reset() {
    GrindAdvisor a;
    for (int i = 0; i < GrindAdvisor::HISTORY + 3; i++)
        a.record(10 + i * 0.5f, 25 + i, 7);
    TEST_ASSERT_EQUAL_INT(GrindAdvisor::HISTORY, a.count());
    char buf[512];
    a.save(buf, sizeof buf);
    GrindAdvisor b;
    b.load(buf);
    TEST_ASSERT_EQUAL_INT(GrindAdvisor::HISTORY, b.count());
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 11.5f, b.at(0).grind);
    TEST_ASSERT_EQUAL_UINT32(7, b.at(0).profile);
    b.reset();
    TEST_ASSERT_EQUAL_INT(0, b.count());
    TEST_ASSERT_EQUAL_FLOAT(GrindAdvisor::DEFAULT_SPU, b.secondsPerUnit());
    b.load("garbage");
    TEST_ASSERT_EQUAL_INT(0, b.count());
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_advice_direction_and_rounding);
    RUN_TEST(test_learns_from_a_pair);
    RUN_TEST(test_ignores_unrelated_shots);
    RUN_TEST(test_save_load_and_reset);
    return UNITY_END();
}

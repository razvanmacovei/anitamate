// Unit tests: the grind advice (display/core/GrindAdvisor.h). Host-side: pio test -e native -f test_grind_advisor.
#include <unity.h>

#include <display/core/GrindAdvisor.h>

void setUp() { /* no shared fixture state */ }
void tearDown() { /* no shared fixture state */ }

// Inside the window: no advice. Fast: finer (negative), slow: coarser, in half units, never more than MAX_STEP.
void test_advice_direction_and_rounding() {
    GrindAdvisor a; // 3.5 s per unit
    TEST_ASSERT_EQUAL_FLOAT(0, a.advise(27, 24, 31, 28));
    TEST_ASSERT_EQUAL_FLOAT(-2.0f, a.advise(21, 24, 31, 28)); // 7 s short / 3.5 = 2 units finer
    TEST_ASSERT_EQUAL_FLOAT(1.0f, a.advise(32, 24, 31, 28));  // 4 s long / 3.5 = 1.14 -> 1 unit coarser
    TEST_ASSERT_EQUAL_FLOAT(-0.5f, a.advise(23.9f, 24, 31, 24.5f)); // just outside: at least half a unit
    TEST_ASSERT_EQUAL_FLOAT(-GrindAdvisor::MAX_STEP, a.advise(5, 24, 31, 28));
}

// A second shot of the same profile at another dial position teaches the seconds per unit (EMA toward the measured).
void test_learns_from_a_pair() {
    GrindAdvisor a;
    const uint32_t p = GrindAdvisor::profileKey("adapt");
    a.record(12, 20, p);
    TEST_ASSERT_EQUAL_FLOAT(GrindAdvisor::DEFAULT_SPU, a.secondsPerUnit()); // nothing to compare yet
    a.record(10, 30, p); // 2 units finer gave 10 s more: 5 s per unit measured
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 3.5f + 0.5f * (5.0f - 3.5f), a.secondsPerUnit());
}

// Other profiles, the same position, or an absurd slope teach nothing.
void test_ignores_unrelated_shots() {
    GrindAdvisor a;
    a.record(12, 20, 1);
    a.record(10, 30, 2);   // another profile
    a.record(10.1f, 31, 2); // within MIN_DIFF of the previous one of its profile
    a.record(12, 20, 3);
    a.record(11, 80, 3);   // 60 s per unit: not believable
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

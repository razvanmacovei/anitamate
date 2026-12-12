#include <display/core/GrindAdvisor.h>
#include <unity.h>

void setUp() {}
void tearDown() {}

// dripS: seconds from the first drops to the target weight
static const char *say(float dripS) {
    static char buf[48];
    grind::text(grind::advise(dripS), buf, sizeof buf);
    return buf;
}

void test_good_window_keeps_the_grind() {
    TEST_ASSERT_EQUAL_STRING("Keep the grind", say(22));
    TEST_ASSERT_EQUAL_STRING("Keep the grind", say(25)); // owner's 9 bar shot, 12 Dec
    TEST_ASSERT_EQUAL_STRING("Keep the grind", say(33)); // owner's Adaptive v3 shot: its preinfusion is not counted
    TEST_ASSERT_EQUAL_STRING("Keep the grind", say(35));
    TEST_ASSERT_EQUAL(1, grind::zone(30));
}

void test_fast_shot_goes_finer_from_the_window_edge() {
    TEST_ASSERT_EQUAL_STRING("Finer: 1 dot lower", say(21));
    TEST_ASSERT_EQUAL_STRING("Finer: 3-4 dots lower", say(15.5f)); // owner's first 9 bar shot, 12 Dec
    TEST_ASSERT_EQUAL_STRING("Finer: 1-2 numbers lower", say(10));
    TEST_ASSERT_EQUAL(0, grind::zone(15));
}

void test_slow_shot_goes_coarser() {
    TEST_ASSERT_EQUAL_STRING("Coarser: 1 dot higher", say(36));
    TEST_ASSERT_EQUAL_STRING("Coarser: 2-3 dots higher", say(40));
    TEST_ASSERT_EQUAL(2, grind::zone(40));
}

void test_far_off_is_capped_at_two_numbers() {
    TEST_ASSERT_EQUAL_STRING("Finer: 2 numbers lower", say(1));
    TEST_ASSERT_EQUAL_STRING("Coarser: 2 numbers higher", say(90));
}

void test_no_drops_no_advice() {
    TEST_ASSERT_EQUAL(0, grind::advise(0).dir);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_good_window_keeps_the_grind);
    RUN_TEST(test_fast_shot_goes_finer_from_the_window_edge);
    RUN_TEST(test_slow_shot_goes_coarser);
    RUN_TEST(test_far_off_is_capped_at_two_numbers);
    RUN_TEST(test_no_drops_no_advice);
    return UNITY_END();
}

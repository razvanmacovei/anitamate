#include <cstring>
#include <display/core/GrindAdvisor.h>
#include <unity.h>

void setUp() {}
void tearDown() {}

static const char *say(float t, float target) {
    static char buf[48];
    grind::text(grind::advise(t, target), buf, sizeof buf);
    return buf;
}

void test_good_window_keeps_the_grind() {
    TEST_ASSERT_EQUAL_STRING("Keep the grind", say(30, 30));
    TEST_ASSERT_EQUAL_STRING("Keep the grind", say(26, 30)); // 0.87
    TEST_ASSERT_EQUAL_STRING("Keep the grind", say(33, 30)); // 1.1
}

void test_fast_shot_goes_finer_in_dots() {
    TEST_ASSERT_EQUAL_STRING("Finer: 1 dot", say(10, 11.9f));  // 1.9 s: under one dot
    TEST_ASSERT_EQUAL_STRING("Finer: 2-3 dots", say(25, 30));  // 5 s = 2.5 dots
    TEST_ASSERT_EQUAL_STRING("Finer: 3-4 dots", say(21, 30));  // 9 s = 4.5 dots
}

void test_slow_shot_goes_coarser() {
    TEST_ASSERT_EQUAL_STRING("Coarser: 1-2 dots", say(37, 33.5f)); // 3.5 s = 1.75 dots
    TEST_ASSERT_EQUAL_STRING("Coarser: 1-2 numbers", say(45, 30)); // 15 s = 7.5 dots
}

void test_far_off_is_capped_at_two_numbers() {
    TEST_ASSERT_EQUAL_STRING("Finer: 2 numbers", say(8, 30));
    TEST_ASSERT_EQUAL_STRING("Coarser: 2 numbers", say(90, 30));
}

void test_no_target_no_advice() {
    TEST_ASSERT_EQUAL(0, grind::advise(20, 0).dir);
    TEST_ASSERT_EQUAL(0, grind::advise(0, 30).dir);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_good_window_keeps_the_grind);
    RUN_TEST(test_fast_shot_goes_finer_in_dots);
    RUN_TEST(test_slow_shot_goes_coarser);
    RUN_TEST(test_far_off_is_capped_at_two_numbers);
    RUN_TEST(test_no_target_no_advice);
    return UNITY_END();
}

#include "unity.h"
#include "power_saving_logic.h"

void setUp(void) {}
void tearDown(void) {}

void test_init_sets_zero_counts_and_enabled_flag(void)
{
    power_saving_stats_t stats;
    power_saving_init(&stats, 1);

    TEST_ASSERT_EQUAL_UINT32(0U, stats.sleep_enter_count);
    TEST_ASSERT_EQUAL_UINT32(0U, stats.sleep_exit_count);
    TEST_ASSERT_EQUAL_INT(1, power_saving_should_sleep(&stats));
}

void test_disabled_sleep_returns_false(void)
{
    power_saving_stats_t stats;
    power_saving_init(&stats, 0);

    TEST_ASSERT_EQUAL_INT(0, power_saving_should_sleep(&stats));
}

void test_record_enter_and_exit_increments_counters(void)
{
    power_saving_stats_t stats;
    power_saving_init(&stats, 1);

    power_saving_record_enter(&stats);
    power_saving_record_exit(&stats);
    power_saving_record_enter(&stats);
    power_saving_record_exit(&stats);

    TEST_ASSERT_EQUAL_UINT32(2U, stats.sleep_enter_count);
    TEST_ASSERT_EQUAL_UINT32(2U, stats.sleep_exit_count);
}

void test_null_pointers_are_handled_safely(void)
{
    power_saving_init(NULL, 1);
    TEST_ASSERT_EQUAL_INT(0, power_saving_should_sleep(NULL));
    power_saving_record_enter(NULL);
    power_saving_record_exit(NULL);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_sets_zero_counts_and_enabled_flag);
    RUN_TEST(test_disabled_sleep_returns_false);
    RUN_TEST(test_record_enter_and_exit_increments_counters);
    RUN_TEST(test_null_pointers_are_handled_safely);
    return UNITY_END();
}

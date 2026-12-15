#include "unity.h"
#include "relay_logic.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_relay_next_stage_cycles_1_2_3_1(void)
{
    TEST_ASSERT_EQUAL(RELAY_STAGE_2, relay_next_stage(RELAY_STAGE_1));
    TEST_ASSERT_EQUAL(RELAY_STAGE_3, relay_next_stage(RELAY_STAGE_2));
    TEST_ASSERT_EQUAL(RELAY_STAGE_1, relay_next_stage(RELAY_STAGE_3));
}

void test_relay_decode_notify_bits(void)
{
    TEST_ASSERT_EQUAL(RELAY_ACTION_NONE, relay_decode_notify_bits(0U));
    TEST_ASSERT_EQUAL(RELAY_ACTION_START, relay_decode_notify_bits(RELAY_START_BIT));
    TEST_ASSERT_EQUAL(RELAY_ACTION_ABORT, relay_decode_notify_bits(RELAY_ABORT_BIT));
    TEST_ASSERT_EQUAL(RELAY_ACTION_ABORT, relay_decode_notify_bits(RELAY_START_BIT | RELAY_ABORT_BIT));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_relay_next_stage_cycles_1_2_3_1);
    RUN_TEST(test_relay_decode_notify_bits);
    return UNITY_END();
}

#include "unity.h"
#include "isr_yield_logic.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_isr_step_stage1_notifies_and_yields_when_target_higher_than_idle(void)
{
    isr_step_result_t res = isr_step_evaluate(ISR_STAGE_TASK1_HIGH, 0, 3);

    TEST_ASSERT_EQUAL(ISR_STAGE_TASK2_MID, res.next_stage);
    TEST_ASSERT_TRUE(res.notify_active_task);
    TEST_ASSERT_TRUE(res.yield_required);
}

void test_isr_step_stage2_advances_to_stage3_with_yield(void)
{
    isr_step_result_t res = isr_step_evaluate(ISR_STAGE_TASK2_MID, 0, 2);

    TEST_ASSERT_EQUAL(ISR_STAGE_TASK3_LOW, res.next_stage);
    TEST_ASSERT_TRUE(res.notify_active_task);
    TEST_ASSERT_TRUE(res.yield_required);
}

void test_isr_step_stage3_advances_to_done_with_yield(void)
{
    isr_step_result_t res = isr_step_evaluate(ISR_STAGE_TASK3_LOW, 0, 1);

    TEST_ASSERT_EQUAL(ISR_STAGE_DONE, res.next_stage);
    TEST_ASSERT_TRUE(res.notify_active_task);
    TEST_ASSERT_TRUE(res.yield_required);
}

void test_isr_step_no_yield_when_interrupted_prio_equal_or_higher(void)
{
    isr_step_result_t equal_prio = isr_step_evaluate(ISR_STAGE_TASK2_MID, 2, 2);
    isr_step_result_t higher_prio = isr_step_evaluate(ISR_STAGE_TASK2_MID, 3, 2);

    TEST_ASSERT_EQUAL(ISR_STAGE_TASK3_LOW, equal_prio.next_stage);
    TEST_ASSERT_TRUE(equal_prio.notify_active_task);
    TEST_ASSERT_FALSE(equal_prio.yield_required);

    TEST_ASSERT_EQUAL(ISR_STAGE_TASK3_LOW, higher_prio.next_stage);
    TEST_ASSERT_TRUE(higher_prio.notify_active_task);
    TEST_ASSERT_FALSE(higher_prio.yield_required);
}

void test_isr_step_done_stage_does_not_notify_or_yield(void)
{
    isr_step_result_t res = isr_step_evaluate(ISR_STAGE_DONE, 0, 3);

    TEST_ASSERT_EQUAL(ISR_STAGE_DONE, res.next_stage);
    TEST_ASSERT_FALSE(res.notify_active_task);
    TEST_ASSERT_FALSE(res.yield_required);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_isr_step_stage1_notifies_and_yields_when_target_higher_than_idle);
    RUN_TEST(test_isr_step_stage2_advances_to_stage3_with_yield);
    RUN_TEST(test_isr_step_stage3_advances_to_done_with_yield);
    RUN_TEST(test_isr_step_no_yield_when_interrupted_prio_equal_or_higher);
    RUN_TEST(test_isr_step_done_stage_does_not_notify_or_yield);
    return UNITY_END();
}

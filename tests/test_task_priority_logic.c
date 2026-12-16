/**
 * @file    test_task_priority_logic.c
 * @brief   Host-side Unity unit tests for pure C task priority swap planning logic.
 */

#include "unity.h"
#include "task_priority_logic.h"

void setUp(void)
{
}

void tearDown(void)
{
}

/* 1. Null state pointer must safely return an empty no-op plan */
void test_null_state_returns_no_swap(void)
{
    task_priority_plan_t plan = task_priority_plan_switch(NULL);

    TEST_ASSERT_EQUAL_INT(0, plan.did_swap);
    TEST_ASSERT_EQUAL_UINT32(0U, plan.raised_task_id);
    TEST_ASSERT_EQUAL_UINT32(0U, plan.lowered_task_id);
}

/* 2. When switch_pending is 0, no priority change should be planned */
void test_no_pending_switch_returns_no_swap(void)
{
    task_priority_state_t state = {
        .p1 = 2U,
        .p2 = 3U,
        .current_task_id = 2U,
        .task1_id = 1U,
        .task2_id = 2U,
        .switch_pending = 0
    };

    task_priority_plan_t plan = task_priority_plan_switch(&state);

    TEST_ASSERT_EQUAL_INT(0, plan.did_swap);
}

/* 3. Task-2 (Prio 3) is currently running and swaps with Task-1 (Prio 2):
 *    Task-1 must be raised FIRST to 3, then Task-2 lowered to 2. */
void test_swap_when_task2_is_running_elevates_task1_first(void)
{
    task_priority_state_t state = {
        .p1 = 2U,
        .p2 = 3U,
        .current_task_id = 2U,
        .task1_id = 1U,
        .task2_id = 2U,
        .switch_pending = 1
    };

    task_priority_plan_t plan = task_priority_plan_switch(&state);

    TEST_ASSERT_EQUAL_INT(1, plan.did_swap);
    TEST_ASSERT_EQUAL_UINT32(3U, plan.next_p1);
    TEST_ASSERT_EQUAL_UINT32(2U, plan.next_p2);

    /* Verify preemption-safe order: peer elevated first, caller lowered last */
    TEST_ASSERT_EQUAL_UINT32(1U, plan.raised_task_id);
    TEST_ASSERT_EQUAL_UINT32(3U, plan.raised_priority);
    TEST_ASSERT_EQUAL_UINT32(2U, plan.lowered_task_id);
    TEST_ASSERT_EQUAL_UINT32(2U, plan.lowered_priority);
}

/* 4. Task-1 (Prio 3) is currently running and swaps back with Task-2 (Prio 2):
 *    Task-2 must be raised FIRST to 3, then Task-1 lowered to 2. */
void test_swap_when_task1_is_running_elevates_task2_first(void)
{
    task_priority_state_t state = {
        .p1 = 3U,
        .p2 = 2U,
        .current_task_id = 1U,
        .task1_id = 1U,
        .task2_id = 2U,
        .switch_pending = 1
    };

    task_priority_plan_t plan = task_priority_plan_switch(&state);

    TEST_ASSERT_EQUAL_INT(1, plan.did_swap);
    TEST_ASSERT_EQUAL_UINT32(2U, plan.next_p1);
    TEST_ASSERT_EQUAL_UINT32(3U, plan.next_p2);

    /* Verify preemption-safe order: peer elevated first, caller lowered last */
    TEST_ASSERT_EQUAL_UINT32(2U, plan.raised_task_id);
    TEST_ASSERT_EQUAL_UINT32(3U, plan.raised_priority);
    TEST_ASSERT_EQUAL_UINT32(1U, plan.lowered_task_id);
    TEST_ASSERT_EQUAL_UINT32(2U, plan.lowered_priority);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_null_state_returns_no_swap);
    RUN_TEST(test_no_pending_switch_returns_no_swap);
    RUN_TEST(test_swap_when_task2_is_running_elevates_task1_first);
    RUN_TEST(test_swap_when_task1_is_running_elevates_task2_first);

    return UNITY_END();
}

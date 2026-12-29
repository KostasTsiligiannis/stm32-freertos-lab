#include "unity.h"
#include "cnt_sema_logic.h"

void setUp(void) {}
void tearDown(void) {}

void test_init_sets_initial_and_max_count(void)
{
    cnt_sema_tracker_t t;
    cnt_sema_init(&t, 10U, 0U);

    TEST_ASSERT_EQUAL_UINT32(10U, t.max_count);
    TEST_ASSERT_EQUAL_UINT32(0U, t.current_count);
    TEST_ASSERT_EQUAL_UINT32(0U, t.dropped_events);
}

void test_give_batch_latches_five_isr_events(void)
{
    cnt_sema_tracker_t t;
    cnt_sema_init(&t, 10U, 0U);

    TEST_ASSERT_EQUAL_INT(0, cnt_sema_give_batch(&t, 5U));
    TEST_ASSERT_EQUAL_UINT32(5U, t.current_count);
    TEST_ASSERT_EQUAL_UINT32(5U, t.total_given);
    TEST_ASSERT_EQUAL_UINT32(0U, t.dropped_events);
}

void test_take_one_drains_tokens_in_sequence(void)
{
    cnt_sema_tracker_t t;
    uint32_t rem = 99U;

    cnt_sema_init(&t, 10U, 0U);
    cnt_sema_give_batch(&t, 5U);

    for (uint32_t expected = 4U; expected <= 4U; expected--)
    {
        TEST_ASSERT_EQUAL_INT(0, cnt_sema_take_one(&t, &rem));
        TEST_ASSERT_EQUAL_UINT32(expected, rem);
        if (expected == 0U)
        {
            break;
        }
    }

    /* Taking when empty must fail cleanly */
    TEST_ASSERT_EQUAL_INT(-1, cnt_sema_take_one(&t, &rem));
}

void test_overflow_beyond_max_count_tracks_dropped_events(void)
{
    cnt_sema_tracker_t t;
    cnt_sema_init(&t, 10U, 0U);

    cnt_sema_give_batch(&t, 12U);
    TEST_ASSERT_EQUAL_UINT32(10U, t.current_count);
    TEST_ASSERT_EQUAL_UINT32(2U, t.dropped_events);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_sets_initial_and_max_count);
    RUN_TEST(test_give_batch_latches_five_isr_events);
    RUN_TEST(test_take_one_drains_tokens_in_sequence);
    RUN_TEST(test_overflow_beyond_max_count_tracks_dropped_events);
    return UNITY_END();
}

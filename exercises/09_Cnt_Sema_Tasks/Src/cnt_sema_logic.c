#include "cnt_sema_logic.h"
#include <stddef.h>

void cnt_sema_init(cnt_sema_tracker_t *tracker, uint32_t max_count, uint32_t initial_count)
{
    if (tracker == NULL)
    {
        return;
    }

    tracker->max_count      = max_count;
    tracker->current_count  = (initial_count <= max_count) ? initial_count : max_count;
    tracker->total_given    = 0U;
    tracker->total_taken    = 0U;
    tracker->dropped_events = 0U;
}

int cnt_sema_give_batch(cnt_sema_tracker_t *tracker, uint32_t events)
{
    if (tracker == NULL)
    {
        return -1;
    }

    for (uint32_t i = 0U; i < events; i++)
    {
        if (tracker->current_count < tracker->max_count)
        {
            tracker->current_count++;
            tracker->total_given++;
        }
        else
        {
            tracker->dropped_events++;
        }
    }

    return 0;
}

int cnt_sema_take_one(cnt_sema_tracker_t *tracker, uint32_t *remaining_out)
{
    if ((tracker == NULL) || (tracker->current_count == 0U))
    {
        return -1;
    }

    tracker->current_count--;
    tracker->total_taken++;

    if (remaining_out != NULL)
    {
        *remaining_out = tracker->current_count;
    }

    return 0;
}

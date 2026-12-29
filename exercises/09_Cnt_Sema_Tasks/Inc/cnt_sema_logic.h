#ifndef CNT_SEMA_LOGIC_H
#define CNT_SEMA_LOGIC_H

#include <stdint.h>

typedef struct
{
    uint32_t max_count;
    uint32_t current_count;
    uint32_t total_given;
    uint32_t total_taken;
    uint32_t dropped_events;
} cnt_sema_tracker_t;

void cnt_sema_init(cnt_sema_tracker_t *tracker, uint32_t max_count, uint32_t initial_count);
int  cnt_sema_give_batch(cnt_sema_tracker_t *tracker, uint32_t events);
int  cnt_sema_take_one(cnt_sema_tracker_t *tracker, uint32_t *remaining_out);

#endif /* CNT_SEMA_LOGIC_H */

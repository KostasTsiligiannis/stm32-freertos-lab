#ifndef RELAY_LOGIC_H
#define RELAY_LOGIC_H

#include <stdint.h>

#define RELAY_START_BIT (1UL << 0)
#define RELAY_ABORT_BIT (1UL << 1)

typedef enum {
    RELAY_STAGE_1 = 1,
    RELAY_STAGE_2 = 2,
    RELAY_STAGE_3 = 3
} relay_stage_t;

typedef enum {
    RELAY_ACTION_NONE = 0,
    RELAY_ACTION_START,
    RELAY_ACTION_ABORT
} relay_action_t;

relay_stage_t relay_next_stage(relay_stage_t current);
relay_action_t relay_decode_notify_bits(uint32_t notified_value);

#endif

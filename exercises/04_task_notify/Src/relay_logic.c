#include "relay_logic.h"

relay_stage_t relay_next_stage(relay_stage_t current)
{
    switch (current) {
        case RELAY_STAGE_1:
            return RELAY_STAGE_2;
        case RELAY_STAGE_2:
            return RELAY_STAGE_3;
        case RELAY_STAGE_3:
        default:
            return RELAY_STAGE_1;
    }
}

relay_action_t relay_decode_notify_bits(uint32_t notified_value)
{
    if ((notified_value & RELAY_ABORT_BIT) != 0U) {
        return RELAY_ACTION_ABORT;
    }
    if ((notified_value & RELAY_START_BIT) != 0U) {
        return RELAY_ACTION_START;
    }
    return RELAY_ACTION_NONE;
}

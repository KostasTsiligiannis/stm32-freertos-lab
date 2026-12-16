#include "isr_yield_logic.h"

isr_step_result_t isr_step_evaluate(
    isr_chain_stage_t current_stage,
    uint32_t interrupted_prio,
    uint32_t target_task_prio
)
{
    isr_step_result_t res = {
        .next_stage = ISR_STAGE_DONE,
        .notify_active_task = false,
        .yield_required = false
    };

    switch (current_stage)
    {
        case ISR_STAGE_TASK1_HIGH:
            res.next_stage = ISR_STAGE_TASK2_MID;
            res.notify_active_task = true;
            res.yield_required = (target_task_prio > interrupted_prio);
            break;

        case ISR_STAGE_TASK2_MID:
            res.next_stage = ISR_STAGE_TASK3_LOW;
            res.notify_active_task = true;
            res.yield_required = (target_task_prio > interrupted_prio);
            break;

        case ISR_STAGE_TASK3_LOW:
            res.next_stage = ISR_STAGE_DONE;
            res.notify_active_task = true;
            res.yield_required = (target_task_prio > interrupted_prio);
            break;

        case ISR_STAGE_DONE:
        default:
            res.next_stage = ISR_STAGE_DONE;
            res.notify_active_task = false;
            res.yield_required = false;
            break;
    }

    return res;
}

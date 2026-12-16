#ifndef ISR_YIELD_LOGIC_H
#define ISR_YIELD_LOGIC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ISR_STAGE_TASK1_HIGH = 1,
    ISR_STAGE_TASK2_MID  = 2,
    ISR_STAGE_TASK3_LOW  = 3,
    ISR_STAGE_DONE       = 4
} isr_chain_stage_t;

typedef struct {
    isr_chain_stage_t next_stage;
    bool notify_active_task;
    bool yield_required;
} isr_step_result_t;

isr_step_result_t isr_step_evaluate(
    isr_chain_stage_t current_stage,
    uint32_t interrupted_prio,
    uint32_t target_task_prio
);

#ifdef __cplusplus
}
#endif

#endif /* ISR_YIELD_LOGIC_H */

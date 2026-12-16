#ifndef TASK_PRIORITY_LOGIC_H
#define TASK_PRIORITY_LOGIC_H

#include <stdint.h>

typedef struct
{
    uint32_t p1;
    uint32_t p2;
    uint32_t current_task_id; /* 1 = Task-1, 2 = Task-2 */
    uint32_t task1_id;
    uint32_t task2_id;
    int switch_pending;
} task_priority_state_t;

typedef struct
{
    int did_swap;
    uint32_t next_p1;
    uint32_t next_p2;
    uint32_t raised_task_id;
    uint32_t raised_priority;
    uint32_t lowered_task_id;
    uint32_t lowered_priority;
} task_priority_plan_t;

task_priority_plan_t task_priority_plan_switch(const task_priority_state_t *state);

#endif /* TASK_PRIORITY_LOGIC_H */
#include "task_priority_logic.h"

task_priority_plan_t task_priority_plan_switch(const task_priority_state_t *state)
{
    task_priority_plan_t plan = {0};

    if (state == 0 || state->switch_pending == 0)
    {
        return plan;
    }

    plan.did_swap = 1;
    plan.next_p1 = state->p2;
    plan.next_p2 = state->p1;

    /* Lower the currently running task's priority last so the higher-priority
     * target task can preempt immediately when its priority is raised first. */
    if (state->current_task_id == state->task1_id)
    {
        plan.raised_task_id = state->task2_id;
        plan.raised_priority = state->p1;
        plan.lowered_task_id = state->task1_id;
        plan.lowered_priority = state->p2;
    }
    else
    {
        plan.raised_task_id = state->task1_id;
        plan.raised_priority = state->p2;
        plan.lowered_task_id = state->task2_id;
        plan.lowered_priority = state->p1;
    }

    return plan;
}
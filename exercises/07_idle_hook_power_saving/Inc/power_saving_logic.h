#ifndef POWER_SAVING_LOGIC_H
#define POWER_SAVING_LOGIC_H

#include <stdint.h>

typedef struct
{
    uint32_t sleep_enter_count;
    uint32_t sleep_exit_count;
    int sleep_enabled;
} power_saving_stats_t;

void power_saving_init(power_saving_stats_t *stats, int enable_sleep);
int  power_saving_should_sleep(const power_saving_stats_t *stats);
void power_saving_record_enter(power_saving_stats_t *stats);
void power_saving_record_exit(power_saving_stats_t *stats);

#endif /* POWER_SAVING_LOGIC_H */

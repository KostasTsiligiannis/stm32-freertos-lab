#include "power_saving_logic.h"

void power_saving_init(power_saving_stats_t *stats, int enable_sleep)
{
    if (stats == 0)
    {
        return;
    }

    stats->sleep_enter_count = 0U;
    stats->sleep_exit_count  = 0U;
    stats->sleep_enabled     = (enable_sleep != 0) ? 1 : 0;
}

int power_saving_should_sleep(const power_saving_stats_t *stats)
{
    if (stats == 0)
    {
        return 0;
    }

    return (stats->sleep_enabled != 0) ? 1 : 0;
}

void power_saving_record_enter(power_saving_stats_t *stats)
{
    if (stats == 0)
    {
        return;
    }

    stats->sleep_enter_count++;
}

void power_saving_record_exit(power_saving_stats_t *stats)
{
    if (stats == 0)
    {
        return;
    }

    stats->sleep_exit_count++;
}

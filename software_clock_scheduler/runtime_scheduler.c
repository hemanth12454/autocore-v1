#include <stddef.h>

#include "runtime_scheduler.h"
#include "runtime_clock.h"
#include "runtime_supervisor.h"

static bool scheduler_initialized = false;
static uint32_t last_evaluation_time_ms = 0U;
static uint32_t evaluation_count = 0U;
static uint32_t evaluation_interval_ms = 0U;

bool runtime_scheduler_init(
    const runtime_scheduler_config_t *config
)
{
    if (scheduler_initialized || config == NULL) {
        return false;
    }

    if (!runtime_clock_is_initialized()) {
        return false;
    }

    if (config->evaluation_interval_ms == 0U ||
        config->evaluation_interval_ms >= 0x80000000U) {
        return false;
    }

    if (!runtime_supervisor_init(
            &config->supervisor,
            runtime_clock_get_ms())) {
        return false;
    }

    evaluation_interval_ms = config->evaluation_interval_ms;
    last_evaluation_time_ms = runtime_clock_get_ms();
    evaluation_count = 0U;
    scheduler_initialized = true;

    return true;
}

bool runtime_scheduler_run(
    system_health_report_t *report
)
{
    uint32_t current_time_ms;

    if (!scheduler_initialized || report == NULL) {
        return false;
    }

    current_time_ms = runtime_clock_get_ms();

    if ((uint32_t)(current_time_ms - last_evaluation_time_ms) <
        evaluation_interval_ms) {
        return false;
    }

    *report = runtime_supervisor_evaluate(current_time_ms);

    last_evaluation_time_ms = current_time_ms;
    evaluation_count++;

    return true;
}

uint32_t runtime_scheduler_get_evaluation_count(void)
{
    return evaluation_count;
}

bool runtime_scheduler_is_initialized(void)
{
    return scheduler_initialized;
}

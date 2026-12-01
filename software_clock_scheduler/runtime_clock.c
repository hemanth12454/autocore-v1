#include "runtime_clock.h"

static uint32_t runtime_clock_time_ms = 0U;
static bool runtime_clock_initialized = false;

void runtime_clock_init(uint32_t initial_time_ms)
{
    runtime_clock_time_ms = initial_time_ms;
    runtime_clock_initialized = true;
}

uint32_t runtime_clock_get_ms(void)
{
    if (!runtime_clock_initialized) {
        return 0U;
    }

    return runtime_clock_time_ms;
}

bool runtime_clock_set_ms(uint32_t time_ms)
{
    if (!runtime_clock_initialized) {
        return false;
    }

    runtime_clock_time_ms = time_ms;

    return true;
}

bool runtime_clock_advance_ms(uint32_t elapsed_ms)
{
    if (!runtime_clock_initialized) {
        return false;
    }

    runtime_clock_time_ms += elapsed_ms;

    return true;
}

bool runtime_clock_is_initialized(void)
{
    return runtime_clock_initialized;
}

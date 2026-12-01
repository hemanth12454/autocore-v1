#include "can_error.h"

#define CAN_ERROR_MAX_COUNT 5U

static uint32_t error_counters[CAN_ERROR_MAX_COUNT];
static can_error_t last_error;

void can_error_init(void)
{
    for (uint32_t i = 0U; i < CAN_ERROR_MAX_COUNT; i++)
    {
        error_counters[i] = 0U;
    }

    last_error = CAN_ERROR_NONE;
}

void can_error_record(can_error_t error)
{
    if (error <= CAN_ERROR_NONE || error >= CAN_ERROR_COUNT)
    {
        return;
    }

    if (error_counters[error] < UINT32_MAX)
    {
        error_counters[error]++;
    }

    last_error = error;
}

uint32_t can_error_get_count(can_error_t error)
{
    if (error <= CAN_ERROR_NONE || error >= CAN_ERROR_COUNT)
    {
        return 0U;
    }

    return error_counters[error];
}

can_error_t can_error_get_last(void)
{
    return last_error;
}

void can_error_clear(void)
{
    for (uint32_t i = 0U; i < CAN_ERROR_MAX_COUNT; i++)
    {
        error_counters[i] = 0U;
    }

    last_error = CAN_ERROR_NONE;
}

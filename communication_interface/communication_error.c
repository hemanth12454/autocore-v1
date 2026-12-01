
#include "communication_error.h"

#define COMM_ERROR_MAX_COUNT 5U

static uint32_t error_counters[COMM_ERROR_MAX_COUNT];
static communication_error_t last_error;

void communication_error_init(void)
{
    for (uint32_t i = 0U; i < COMM_ERROR_MAX_COUNT; i++) {
        error_counters[i] = 0U;
    }

    last_error = COMM_ERROR_NONE;
}

void communication_error_record(communication_error_t error)
{
    if (error <= COMM_ERROR_NONE ||
        error >= COMM_ERROR_COUNT) {
        return;
    }

    if (error_counters[error] < UINT32_MAX) {
    error_counters[error]++;
}

    last_error = error;
}

uint32_t communication_error_get_count(
    communication_error_t error
)
{
    if (error <= COMM_ERROR_NONE ||
        error >= COMM_ERROR_COUNT) {
        return 0U;
    }

    return error_counters[error];
}

communication_error_t communication_error_get_last(void)
{
    return last_error;
}

void communication_error_clear(void)
{
    for (uint32_t i = 0U; i < COMM_ERROR_MAX_COUNT; i++) {
        error_counters[i] = 0U;
    }

    last_error = COMM_ERROR_NONE;
}

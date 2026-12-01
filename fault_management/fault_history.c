#include "fault_history.h"
#include <stdbool.h>
#include <stddef.h>

static diagnostic_code_t history[FAULT_HISTORY_CAPACITY];
static uint32_t next_index;
static uint32_t stored_count;

void fault_history_init(void)
{
    next_index = 0;
    stored_count = 0;
}

void fault_history_record(diagnostic_code_t code)
{
    history[next_index] = code;

    next_index = (next_index + 1) % FAULT_HISTORY_CAPACITY;

    if (stored_count < FAULT_HISTORY_CAPACITY) {
        stored_count++;
    }
}

uint32_t fault_history_count(void)
{
    return stored_count;
}


bool fault_history_get(uint32_t index, diagnostic_code_t *out_code)
{
    if (out_code == NULL || index >= stored_count) {
        return false;
    }

    uint32_t oldest_index =
        (next_index + FAULT_HISTORY_CAPACITY - stored_count)
        % FAULT_HISTORY_CAPACITY;

    uint32_t physical_index =
        (oldest_index + index) % FAULT_HISTORY_CAPACITY;

    *out_code = history[physical_index];

    return true;
}


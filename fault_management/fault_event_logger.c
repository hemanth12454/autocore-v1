#include <stddef.h>
#include "fault_event_logger.h"

static fault_event_t events[FAULT_EVENT_CAPACITY];
static uint32_t event_count;
static uint32_t next_write;
static uint32_t next_sequence;

static bool valid_event_type(fault_event_type_t type)
{
    return type <= FAULT_EVENT_CLEARED;
}

static bool valid_fault_code(diagnostic_code_t code)
{
    return code > DIAG_OK &&
           code <= DIAG_WATCHDOG_TIMEOUT;
}

void fault_event_logger_init(void)
{
    event_count = 0U;
    next_write = 0U;
    next_sequence = 0U;
}

void fault_event_logger_record(fault_event_type_t type,
                               diagnostic_code_t code)
{
    if (!valid_event_type(type) || !valid_fault_code(code)) {
        return;
    }

    events[next_write].type = type;
    events[next_write].code = code;
    events[next_write].sequence = next_sequence++;

    next_write = (next_write + 1U) % FAULT_EVENT_CAPACITY;

    if (event_count < FAULT_EVENT_CAPACITY) {
        event_count++;
    }
}

uint32_t fault_event_logger_count(void)
{
    return event_count;
}

bool fault_event_logger_get(uint32_t index,
                            fault_event_t *out_event)
{
    if (out_event == NULL || index >= event_count) {
        return false;
    }

    uint32_t oldest =
        (next_write + FAULT_EVENT_CAPACITY - event_count)
        % FAULT_EVENT_CAPACITY;

    uint32_t slot = (oldest + index) % FAULT_EVENT_CAPACITY;

    *out_event = events[slot];
    return true;
}

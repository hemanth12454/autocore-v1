#ifndef FAULT_EVENT_LOGGER_H
#define FAULT_EVENT_LOGGER_H

#include <stdbool.h>
#include <stdint.h>
#include "ecu_diagnostics.h"

#define FAULT_EVENT_CAPACITY 8U

typedef enum {
    FAULT_EVENT_ACTIVATED = 0,
    FAULT_EVENT_REPEATED,
    FAULT_EVENT_CLEARED
} fault_event_type_t;

typedef struct {
    fault_event_type_t type;
    diagnostic_code_t code;
    uint32_t sequence;
} fault_event_t;

void fault_event_logger_init(void);

void fault_event_logger_record(fault_event_type_t type,
                               diagnostic_code_t code);

uint32_t fault_event_logger_count(void);

bool fault_event_logger_get(uint32_t index,
                            fault_event_t *out_event);

#endif

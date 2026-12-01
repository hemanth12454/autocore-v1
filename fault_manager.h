
#ifndef FAULT_MANAGER_H
#define FAULT_MANAGER_H

#include <stdbool.h>
#include <stdint.h>
#include "ecu_diagnostics.h"

typedef enum {
    FAULT_SEVERITY_NONE = 0,
    FAULT_SEVERITY_WARNING,
    FAULT_SEVERITY_CRITICAL
} fault_severity_t;

typedef struct {
    diagnostic_code_t code;
    fault_severity_t severity;
    uint32_t occurrence_count;
    bool active;
} fault_record_t;

void fault_manager_init(void);

bool fault_manager_report(diagnostic_code_t code);

bool fault_manager_clear(diagnostic_code_t code);

bool fault_manager_get(diagnostic_code_t code,
                       fault_record_t *out_record);

#endif

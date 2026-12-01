
#ifndef FAULT_HISTORY_H
#define FAULT_HISTORY_H

#include <stdbool.h>
#include <stdint.h>
#include "ecu_diagnostics.h"

#define FAULT_HISTORY_CAPACITY 5

void fault_history_init(void);
void fault_history_record(diagnostic_code_t code);
uint32_t fault_history_count(void);

bool fault_history_get(uint32_t index, diagnostic_code_t *out_code);

#endif


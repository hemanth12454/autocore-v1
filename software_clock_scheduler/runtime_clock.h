#ifndef RUNTIME_CLOCK_H
#define RUNTIME_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

void runtime_clock_init(uint32_t initial_time_ms);

uint32_t runtime_clock_get_ms(void);

bool runtime_clock_set_ms(uint32_t time_ms);

bool runtime_clock_advance_ms(uint32_t elapsed_ms);

bool runtime_clock_is_initialized(void);

#endif

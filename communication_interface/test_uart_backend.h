#ifndef TEST_UART_BACKEND_H
#define TEST_UART_BACKEND_H

#include <stdbool.h>
#include <stdint.h>

void test_uart_backend_reset(void);

bool test_uart_backend_read(uint8_t *data);

uint32_t test_uart_backend_get_length(void);

#endif

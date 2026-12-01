
#ifndef UART_DRIVER_H
#define UART_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

void uart_init(void);

bool uart_transmit_byte(uint8_t data);

bool uart_receive_byte(uint8_t *data);

void uart_simulate_receive(uint8_t data);

bool uart_simulate_get_transmitted_byte(uint8_t *data);

/* Communication error monitoring. */
uint32_t uart_get_rx_overflow_count(void);

#endif


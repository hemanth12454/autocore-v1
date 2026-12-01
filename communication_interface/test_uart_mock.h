#ifndef TEST_UART_MOCK_H
#define TEST_UART_MOCK_H

#include <stdbool.h>
#include <stdint.h>

/* Configure simulated UART transmission failure. */
void uart_mock_set_tx_failure(bool enabled);

/* Configure simulated RX overflow count. */
void uart_mock_set_rx_overflow_count(uint32_t count);

/* Retrieve the number of successfully transmitted bytes. */
uint32_t uart_mock_get_tx_count(void);

#endif

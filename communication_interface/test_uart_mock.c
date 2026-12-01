#include "uart_driver.h"
#include "test_uart_mock.h"

#include <stddef.h>

static bool uart_initialized;
static bool tx_failure_enabled;

static uint32_t tx_count;
static uint32_t rx_overflow_count;

static uint8_t tx_last_byte;

void uart_init(void)
{
    uart_initialized = true;
    tx_failure_enabled = false;

    tx_count = 0U;
    rx_overflow_count = 0U;
    tx_last_byte = 0U;
}

bool uart_transmit_byte(uint8_t data)
{
    if (!uart_initialized || tx_failure_enabled) {
        return false;
    }

    tx_last_byte = data;
    tx_count++;

    return true;
}

bool uart_receive_byte(uint8_t *data)
{
    if (!uart_initialized || data == NULL) {
        return false;
    }

    return false;
}

void uart_simulate_receive(uint8_t data)
{
    (void)data;
}

bool uart_simulate_get_transmitted_byte(uint8_t *data)
{
    if (!uart_initialized || data == NULL) {
        return false;
    }

    *data = tx_last_byte;

    return true;
}

uint32_t uart_get_rx_overflow_count(void)
{
    return rx_overflow_count;
}

void uart_mock_set_tx_failure(bool enabled)
{
    tx_failure_enabled = enabled;
}

void uart_mock_set_rx_overflow_count(uint32_t count)
{
    rx_overflow_count = count;
}

uint32_t uart_mock_get_tx_count(void)
{
    return tx_count;
}

#include "uart_driver.h"
#include <stddef.h>

#define UART_RX_BUFFER_SIZE 16U

static uint8_t tx_last_byte;
static uint8_t rx_buffer[UART_RX_BUFFER_SIZE];

static uint32_t rx_head;
static uint32_t rx_tail;
static uint32_t rx_count;
static uint32_t rx_overflow_count;
static bool uart_initialized;

void uart_init(void)
{
    tx_last_byte = 0U;

    rx_head = 0U;
    rx_tail = 0U;
    rx_count = 0U;
    rx_overflow_count = 0U;
    uart_initialized = true;
}

bool uart_transmit_byte(uint8_t data)
{
    if (!uart_initialized) {
        return false;
    }

    tx_last_byte = data;

    return true;
}

bool uart_receive_byte(uint8_t *data)
{
    if (!uart_initialized || data == NULL || rx_count == 0U) {
        return false;
    }

    *data = rx_buffer[rx_tail];

    rx_tail = (rx_tail + 1U) % UART_RX_BUFFER_SIZE;
    rx_count--;

    return true;
}

void uart_simulate_receive(uint8_t data)
{
    if (!uart_initialized) {
        return;
    }

    /* Detect receive buffer overflow. */
    if (rx_count >= UART_RX_BUFFER_SIZE) {
        if (rx_overflow_count < UINT32_MAX) {
            rx_overflow_count++;
        }

        return;
    }

    /* Store the received byte. */
    rx_buffer[rx_head] = data;

    rx_head = (rx_head + 1U) % UART_RX_BUFFER_SIZE;
    rx_count++;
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

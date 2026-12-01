#include "uart_driver.h"
#include "test_uart_backend.h"

#include <stddef.h>

#define TEST_TX_BUFFER_SIZE 128U

static uint8_t tx_buffer[TEST_TX_BUFFER_SIZE];
static uint32_t tx_count;
static uint32_t tx_read_index;

void test_uart_backend_reset(void)
{
    tx_count = 0U;
    tx_read_index = 0U;
}

void uart_init(void)
{
    test_uart_backend_reset();
}

bool uart_transmit_byte(uint8_t data)
{
    if (tx_count >= TEST_TX_BUFFER_SIZE) {
        return false;
    }

    tx_buffer[tx_count] = data;
    tx_count++;

    return true;
}

bool test_uart_backend_read(uint8_t *data)
{
    if (data == NULL || tx_read_index >= tx_count) {
        return false;
    }

    *data = tx_buffer[tx_read_index];
    tx_read_index++;

    return true;
}

uint32_t test_uart_backend_get_length(void)
{
    return tx_count;
}

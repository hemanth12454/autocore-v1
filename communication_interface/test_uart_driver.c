#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "uart_driver.h"

static uint32_t tests_passed = 0U;
static uint32_t tests_failed = 0U;

static void check_result(bool condition, const char *test_name)
{
    if (condition) {
        tests_passed++;
        printf("[PASS] %s\n", test_name);
    } else {
        tests_failed++;
        printf("[FAIL] %s\n", test_name);
    }
}

int main(void)
{
    uint8_t received_data = 0U;
    uint8_t transmitted_data = 0U;

    /* Test 1: Reject transmission before initialization. */
    check_result(
        !uart_transmit_byte(0x41U),
        "Reject transmission before initialization"
    );

    /* Test 2: Initialize UART. */
    uart_init();
    check_result(
         uart_get_rx_overflow_count() == 0U,
         "RX overflow counter starts at zero"
    );
    check_result(
        uart_transmit_byte(0x41U),
        "Transmit one byte"
    );

    /* Test 3: Verify transmitted byte. */
    check_result(
        uart_simulate_get_transmitted_byte(&transmitted_data),
        "Read transmitted byte"
    );

    check_result(
        transmitted_data == 0x41U,
        "Verify transmitted byte value"
    );

    /* Test 4: Receive a simulated byte. */
    uart_simulate_receive(0x42U);

    check_result(
        uart_receive_byte(&received_data),
        "Receive one byte"
    );

    check_result(
        received_data == 0x42U,
        "Verify received byte value"
    );

    /* Test 5: Reject receive when buffer is empty. */
    check_result(
        !uart_receive_byte(&received_data),
        "Reject receive when buffer is empty"
    );

    /* Test 6: Validate NULL pointer handling. */
    check_result(
        !uart_receive_byte(NULL),
        "Reject NULL receive pointer"
    );

    check_result(
        !uart_simulate_get_transmitted_byte(NULL),
        "Reject NULL transmit inspection pointer"
    );

    /* Test 7: Verify FIFO order. */
    uart_simulate_receive(0x11U);
    uart_simulate_receive(0x22U);
    uart_simulate_receive(0x33U);

    check_result(
        uart_receive_byte(&received_data) &&
        received_data == 0x11U,
        "FIFO first byte"
    );

    check_result(
        uart_receive_byte(&received_data) &&
        received_data == 0x22U,
        "FIFO second byte"
    );

    check_result(
        uart_receive_byte(&received_data) &&
        received_data == 0x33U,
        "FIFO third byte"
    );

    /* Test 8: Verify initialization resets the buffer. */
    uart_simulate_receive(0x55U);

    uart_init();

    check_result(
        !uart_receive_byte(&received_data),
        "Initialization clears receive buffer"
    );    /* Test 9: Verify receive buffer capacity. */
    bool capacity_test_passed = true;

    for (uint8_t i = 0U; i < 16U; i++) {
        uart_simulate_receive(i);
    }

    /* The 17th byte should be discarded when the buffer is full. */
    uart_simulate_receive(0xEEU);

    for (uint8_t i = 0U; i < 16U; i++) {
        if (!uart_receive_byte(&received_data) ||
            received_data != i) {
            capacity_test_passed = false;
        }
    }

    check_result(
        capacity_test_passed,
        "Receive buffer stores 16 bytes in FIFO order"
    );
    check_result(
         uart_get_rx_overflow_count() == 1U,
         "RX overflow counter increments when buffer is full"
    );

    check_result(
        !uart_receive_byte(&received_data),
        "Receive buffer rejects additional data when empty"
    );

    /* Test 10: Verify circular buffer wraparound. */
    bool wraparound_test_passed = true;

    /* Insert 12 bytes. */
    for (uint8_t i = 0U; i < 12U; i++) {
        uart_simulate_receive((uint8_t)(0x40U + i));
    }

    /* Remove 8 bytes. */
    for (uint8_t i = 0U; i < 8U; i++) {
        if (!uart_receive_byte(&received_data) ||
            received_data != (uint8_t)(0x40U + i)) {
            wraparound_test_passed = false;
        }
    }

    /* Insert another 8 bytes, forcing the head to wrap around. */
    for (uint8_t i = 0U; i < 8U; i++) {
        uart_simulate_receive((uint8_t)(0x50U + i));
    }

    /* Verify the remaining 12 bytes in FIFO order. */
    for (uint8_t i = 8U; i < 12U; i++) {
        if (!uart_receive_byte(&received_data) ||
            received_data != (uint8_t)(0x40U + i)) {
            wraparound_test_passed = false;
        }
    }

    for (uint8_t i = 0U; i < 8U; i++) {
        if (!uart_receive_byte(&received_data) ||
            received_data != (uint8_t)(0x50U + i)) {
            wraparound_test_passed = false;
        }
    }

    check_result(
        wraparound_test_passed,
        "Circular buffer wraparound preserves FIFO order"
    );
/* Test 11: Verify multiple RX overflow events. */

/* Buffer is empty after the wraparound test. */
for (uint8_t i = 0U; i < 16U; i++) {
    uart_simulate_receive(i);
}

/* Three additional bytes should be discarded. */
uart_simulate_receive(0xA1U);
uart_simulate_receive(0xA2U);
uart_simulate_receive(0xA3U);

check_result(
    uart_get_rx_overflow_count() == 4U,
    "RX overflow counter tracks multiple discarded bytes"
);

/* Reading data must not change the overflow counter. */
uart_receive_byte(&received_data);

check_result(
    uart_get_rx_overflow_count() == 4U,
    "Reading received data does not change overflow count"
);

/* Reinitialize UART and verify counter reset. */
uart_init();

check_result(
    uart_get_rx_overflow_count() == 0U,
    "UART initialization resets RX overflow counter"
);

    printf("\n-----------------------------\n");
    printf("COMMUNICATION INTERFACE - UART DRIVER TEST RESULTS\n");
    printf("-----------------------------\n");

    printf("Tests Passed : %u\n", (unsigned int)tests_passed);
    printf("Tests Failed : %u\n", (unsigned int)tests_failed);

    if (tests_failed == 0U) {
        printf("RESULT: ALL TESTS PASSED\n");
    } else {
        printf("RESULT: TEST FAILURE\n");
    }

    return (tests_failed == 0U) ? 0 : 1;
}

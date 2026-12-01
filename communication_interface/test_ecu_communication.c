#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "ecu_communication.h"
#include "communication_error.h"
#include "test_uart_mock.h"
#include "ecu_state.h"
#include "ecu_diagnostics.h"

static uint32_t tests_passed = 0U;
static uint32_t tests_failed = 0U;

static void check_result(bool condition, const char *description)
{
    if (condition) {
        printf("[PASS] %s\n", description);
        tests_passed++;
    } else {
        printf("[FAIL] %s\n", description);
        tests_failed++;
    }
}

int main(void)
{
    vehicle_sensor_data_t data = {
        .temperature = {
            .value = 25,
            .available = true
        },
        .speed = {
            .value = 40,
            .available = true
        }
    };

    /* Test 1: Initialize ECU communication. */
    ecu_communication_init();

    check_result(
        communication_error_get_last() == COMM_ERROR_NONE,
        "Communication error manager initializes correctly"
    );

    /* Test 2: Process normal sensor data. */
    diagnostic_code_t result =
        ecu_communication_process(&data);

    check_result(
        result == DIAG_OK,
        "Normal sensor data produces DIAG_OK"
    );

    /* Test 3: Verify status bytes were transmitted. */
    check_result(
        uart_mock_get_tx_count() > 0U,
        "ECU status message is transmitted successfully"
    );

    /* Test 4: Verify high-temperature warning. */
    data.temperature.value = 105;

    result = ecu_communication_process(&data);

    check_result(
        result == DIAG_TEMP_HIGH &&
        ecu_state_get() == ECU_STATE_WARNING,
        "High temperature produces WARNING state"
    );

    /* Test 5: Simulate UART transmission failure. */
    uart_mock_set_tx_failure(true);

    (void)ecu_communication_process(&data);

    check_result(
        communication_error_get_count(COMM_ERROR_TX_FAILURE) == 1U,
        "UART transmission failure is recorded"
    );

    /* Restore successful transmission. */
    uart_mock_set_tx_failure(false);

    /* Test 6: Simulate three RX overflow events. */
    uart_mock_set_rx_overflow_count(3U);

    (void)ecu_communication_process(&data);

    check_result(
        communication_error_get_count(COMM_ERROR_RX_OVERFLOW) == 3U,
        "Three RX overflow events are recorded"
    );

    /* Test 7: Verify previously observed overflows are not recounted. */
    (void)ecu_communication_process(&data);

    check_result(
        communication_error_get_count(COMM_ERROR_RX_OVERFLOW) == 3U,
        "Previously recorded RX overflows are not counted again"
    );/* Test 8: Detect additional overflow events. */
uart_mock_set_rx_overflow_count(5U);

(void)ecu_communication_process(&data);

check_result(
    communication_error_get_count(COMM_ERROR_RX_OVERFLOW) == 5U,
    "Only two additional RX overflows are recorded"
);

/* Test 9: Detect UART counter reset. */
uart_mock_set_rx_overflow_count(1U);

(void)ecu_communication_process(&data);

check_result(
    communication_error_get_count(COMM_ERROR_RX_OVERFLOW) == 6U,
    "RX overflow counter reset is handled correctly"
);

    printf("\n-----------------------------\n");
    printf("COMMUNICATION INTERFACE - ECU COMMUNICATION TEST RESULTS\n");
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

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "ecu_communication.h"
#include "ecu_state.h"
#include "ecu_diagnostics.h"
#include "can_bus.h"
#include "can_ids.h"
#include "can_message.h"
#include "test_uart_mock.h"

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

static bool receive_message(
    uint32_t expected_id,
    uint8_t expected_dlc,
    uint8_t expected_first_byte)
{
    can_message_t message;

    if (!can_bus_receive(&message)) {
        return false;
    }

    return message.identifier == expected_id &&
           message.dlc == expected_dlc &&
           message.data[0] == expected_first_byte;
}

int main(void)
{
    vehicle_sensor_data_t data = {
        .temperature = {25, true},
        .speed = {40, true}
    };

    can_bus_init();
    ecu_communication_init();

    /* Test 1: Process normal sensor data. */
    diagnostic_code_t result =
        ecu_communication_process(&data);

    check_result(
        result == DIAG_OK,
        "Normal sensor data is processed successfully"
    );

    /* Test 2: Verify UART transmission. */
    check_result(
        uart_mock_get_tx_count() > 0U,
        "UART status message is transmitted"
    );

    /* Test 3: Verify four CAN messages. */
    check_result(
        can_bus_get_message_count() == 4U,
        "Two sensor messages and two status messages are queued"
    );

    /* Test 4: Temperature CAN message. */
    check_result(
        receive_message(
            CAN_ID_ENGINE_TEMPERATURE, 4U, 25U),
        "Temperature CAN message is correct"
    );

    /* Test 5: Speed CAN message. */
    check_result(
        receive_message(
            CAN_ID_VEHICLE_SPEED, 4U, 40U),
        "Speed CAN message is correct"
    );

    /* Test 6: ECU state message. */
    check_result(
        receive_message(
            CAN_ID_ECU_STATUS, 1U, ECU_STATE_NORMAL),
        "CAN message reports NORMAL ECU state"
    );

    /* Test 7: Diagnostic status message. */
    check_result(
        receive_message(
            CAN_ID_DIAGNOSTIC_STATUS, 1U, DIAG_OK),
        "CAN message reports DIAG_OK"
    );

    /* Test 8: High-temperature condition. */
    data.temperature.value = 105;

    result = ecu_communication_process(&data);

    check_result(
        result == DIAG_TEMP_HIGH &&
        ecu_state_get() == ECU_STATE_WARNING,
        "High temperature produces WARNING state"
    );

    check_result(
        can_bus_get_message_count() == 4U,
        "Warning condition generates four CAN messages"
    );

    /* Test 9: Sensor unavailable condition. */
    while (can_bus_receive(&(can_message_t){0})) {
        /* Clear previously queued messages. */
    }

    data.temperature.available = false;

    result = ecu_communication_process(&data);

    check_result(
        result == DIAG_TEMP_SENSOR_FAILURE &&
        ecu_state_get() == ECU_STATE_FAULT,
        "Unavailable temperature sensor produces FAULT state"
    );

    check_result(
        can_bus_get_message_count() == 3U,
        "Unavailable temperature is skipped in CAN transmission"
    );

    printf("\n-------------------------------------\n");
    printf("COMMUNICATION INTERFACE - UART AND CAN ECU INTEGRATION TEST RESULTS\n");
    printf("-------------------------------------\n");
    printf("Tests Passed : %u\n", (unsigned int)tests_passed);
    printf("Tests Failed : %u\n", (unsigned int)tests_failed);

    if (tests_failed == 0U) {
        printf("RESULT: ALL TESTS PASSED\n");
        return 0;
    }

    printf("RESULT: TEST FAILURES DETECTED\n");
    return 1;
}

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "ecu_can_interface.h"
#include "can_bus.h"
#include "can_ids.h"

static unsigned int tests_passed = 0U;
static unsigned int tests_failed = 0U;

static void check_result(bool condition, const char *description)
{
    if (condition)
    {
        printf("[PASS] %s\n", description);
        tests_passed++;
    }
    else
    {
        printf("[FAIL] %s\n", description);
        tests_failed++;
    }
}

static int32_t decode_int32(const uint8_t *data)
{
    uint32_t value =
        (uint32_t)data[0] |
        ((uint32_t)data[1] << 8U) |
        ((uint32_t)data[2] << 16U) |
        ((uint32_t)data[3] << 24U);

    return (int32_t)value;
}

int main(void)
{
    vehicle_sensor_data_t sensor_data = {
        .temperature = {100, true},
        .speed = {80, true}
    };

    can_message_t received = {0};

    can_bus_init();

    /* Test 1: Sensor data transmission */
    check_result(ecu_can_transmit_sensor_data(&sensor_data),
                 "Sensor data transmission succeeds");

    /* Test 2: Two sensor messages */
    check_result(can_bus_get_message_count() == 2U,
                 "Temperature and speed messages are queued");

    /* Test 3: Temperature identifier */
    check_result(can_bus_receive(&received) &&
                 received.identifier == CAN_ID_ENGINE_TEMPERATURE,
                 "Temperature CAN identifier is correct");

    /* Test 4: Temperature payload */
    check_result(received.dlc == 4U &&
                 decode_int32(received.data) == 100,
                 "Temperature payload is correctly encoded");

    /* Test 5: Speed identifier */
    check_result(can_bus_receive(&received) &&
                 received.identifier == CAN_ID_VEHICLE_SPEED,
                 "Speed CAN identifier is correct");

    /* Test 6: Speed payload */
    check_result(received.dlc == 4U &&
                 decode_int32(received.data) == 80,
                 "Speed payload is correctly encoded");

    /* Test 7: ECU status transmission */
    check_result(ecu_can_transmit_status(
                     ECU_STATE_WARNING,
                     DIAG_TEMP_HIGH),
                 "ECU status and diagnostic messages transmit");

    /* Test 8: ECU status message */
    check_result(can_bus_receive(&received) &&
                 received.identifier == CAN_ID_ECU_STATUS &&
                 received.dlc == 1U &&
                 received.data[0] == ECU_STATE_WARNING,
                 "ECU status message contains the correct state");

    /* Test 9: Diagnostic message */
    check_result(can_bus_receive(&received) &&
                 received.identifier == CAN_ID_DIAGNOSTIC_STATUS &&
                 received.dlc == 1U &&
                 received.data[0] == DIAG_TEMP_HIGH,
                 "Diagnostic message contains the correct code");

    /* Test 10: Unavailable temperature */
    can_bus_init();

    sensor_data.temperature.available = false;

    check_result(ecu_can_transmit_sensor_data(&sensor_data) &&
                 can_bus_get_message_count() == 1U,
                 "Unavailable temperature message is skipped");

    /* Test 11: NULL sensor input */
    check_result(!ecu_can_transmit_sensor_data(NULL),
                 "NULL sensor input is rejected");

    printf("\n-----------------------------\n");
    printf("COMMUNICATION INTERFACE - ECU CAN INTERFACE TEST RESULTS\n");
    printf("-----------------------------\n");
    printf("Tests Passed : %u\n", tests_passed);
    printf("Tests Failed : %u\n", tests_failed);

    if (tests_failed == 0U)
    {
        printf("RESULT: ALL TESTS PASSED\n");
        return 0;
    }

    printf("RESULT: TEST FAILURES DETECTED\n");
    return 1;
}

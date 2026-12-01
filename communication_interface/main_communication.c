#include <stdbool.h>
#include <stdint.h>

#include "ecu_communication.h"
#include "ecu_state.h"
#include "ecu_diagnostics.h"
#include "can_bus.h"
#include "can_ids.h"
#include "can_message.h"
#include "uart_driver.h"

/* GDB-visible test results */
volatile uint32_t arm_comm_test_complete = 0U;
volatile uint32_t arm_comm_test_passed = 0U;
volatile uint32_t arm_comm_test_failed = 0U;

volatile uint32_t arm_comm_last_diagnostic = 0U;
volatile uint32_t arm_comm_final_state = 0U;
volatile uint32_t arm_comm_can_count = 0U;
volatile uint32_t arm_comm_uart_last_byte = 0U;

static void check_result(bool condition)
{
    if (condition) {
        arm_comm_test_passed++;
    } else {
        arm_comm_test_failed++;
    }
}

static bool check_can_message(
    uint32_t expected_id,
    uint8_t expected_dlc,
    uint8_t expected_byte)
{
    can_message_t message;

    if (!can_bus_receive(&message)) {
        return false;
    }

    return message.identifier == expected_id &&
           message.dlc == expected_dlc &&
           message.data[0] == expected_byte;
}

int main(void)
{
    vehicle_sensor_data_t data = {
        .temperature = {25, true},
        .speed = {40, true}
    };

    uint8_t last_uart_byte = 0U;
    diagnostic_code_t result;

    /* Initialize ECU communication. */
    ecu_communication_init();

    check_result(ecu_state_get() == ECU_STATE_INIT);

    /* Test 1: Normal operating conditions. */
    result = ecu_communication_process(&data);

    arm_comm_last_diagnostic = (uint32_t)result;

    check_result(result == DIAG_OK);
    check_result(ecu_state_get() == ECU_STATE_NORMAL);

    /* Test 2: UART transmission. */
    check_result(
        uart_simulate_get_transmitted_byte(&last_uart_byte));

    arm_comm_uart_last_byte = (uint32_t)last_uart_byte;

    check_result(last_uart_byte == '\n');

    /* Test 3: Verify four CAN messages. */
    arm_comm_can_count = can_bus_get_message_count();

    check_result(arm_comm_can_count == 4U);

    /* Test 4: Temperature message. */
    check_result(check_can_message(
        CAN_ID_ENGINE_TEMPERATURE, 4U, 25U));

    /* Test 5: Speed message. */
    check_result(check_can_message(
        CAN_ID_VEHICLE_SPEED, 4U, 40U));

    /* Test 6: ECU state message. */
    check_result(check_can_message(
        CAN_ID_ECU_STATUS, 1U, ECU_STATE_NORMAL));

    /* Test 7: Diagnostic message. */
    check_result(check_can_message(
        CAN_ID_DIAGNOSTIC_STATUS, 1U, DIAG_OK));

    /* Test 8: High engine temperature. */
    data.temperature.value = 105;

    result = ecu_communication_process(&data);

    arm_comm_last_diagnostic = (uint32_t)result;

    check_result(
        result == DIAG_TEMP_HIGH &&
        ecu_state_get() == ECU_STATE_WARNING);

    check_result(can_bus_get_message_count() == 4U);

    /* Test 9: Unavailable temperature sensor. */
    while (can_bus_receive(&(can_message_t){0})) {
        /* Drain the previous CAN messages. */
    }

    data.temperature.available = false;

    result = ecu_communication_process(&data);

    arm_comm_last_diagnostic = (uint32_t)result;

    check_result(
        result == DIAG_TEMP_SENSOR_FAILURE &&
        ecu_state_get() == ECU_STATE_FAULT);

    check_result(can_bus_get_message_count() == 3U);

    /* Verify final CAN diagnostic message. */
    while (can_bus_receive(&(can_message_t){0})) {
        /* Drain queued messages. */
    }

    arm_comm_final_state = (uint32_t)ecu_state_get();

    /* Publish results for GDB. */
    arm_comm_test_complete = 1U;

    for (;;) {
        __asm volatile ("nop");
    }
}

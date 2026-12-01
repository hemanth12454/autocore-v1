
#include <stdint.h>

#include "diagnostic_service.h"
#include "diagnostic_protocol.h"
#include "diagnostic_dtc.h"
#include "diagnostic_data.h"
#include "diagnostic_request.h"

#include "../ecu_application.h"
#include "../ecu_state.h"
#include "../fault_manager.h"
#include "../fault_history.h"
#include "../sensor_acquisition.h"
#include "../temperature_sensor.h"
#include "../speed_sensor.h"

/*
 * AutoCore Milestone 6
 * Lab 06.08 - ARM Diagnostic Application
 *
 * GDB-visible test results.
 */
volatile uint32_t arm_diag_test_complete = 0U;
volatile uint32_t arm_diag_test_passed = 0U;
volatile uint32_t arm_diag_test_failed = 0U;

volatile uint32_t arm_diag_response_sid = 0U;
volatile uint32_t arm_diag_response_dlc = 0U;
volatile uint32_t arm_diag_response_data[8] = {0U};

volatile uint32_t arm_diag_final_state = 0U;
volatile uint32_t arm_diag_history_before_clear = 0U;
volatile uint32_t arm_diag_history_after_clear = 0U;
volatile uint32_t arm_diag_occurrence_before_clear = 0U;
volatile uint32_t arm_diag_occurrence_after_clear = 0U;
volatile uint32_t arm_diag_active_after_clear = 0U;

static void record_result(bool passed)
{
    if (passed) {
        arm_diag_test_passed++;
    } else {
        arm_diag_test_failed++;
    }
}

static void capture_response(const can_message_t *response)
{
    uint32_t i;

    arm_diag_response_sid = response->data[0];
    arm_diag_response_dlc = response->dlc;

    for (i = 0U; i < 8U; i++) {
        arm_diag_response_data[i] =
            (i < response->dlc) ? response->data[i] : 0U;
    }
}

static can_message_t create_request(
    uint8_t service,
    uint8_t dlc,
    uint8_t byte1,
    uint8_t byte2,
    uint8_t byte3)
{
    can_message_t request = {0};

    request.identifier = DIAG_CAN_REQUEST_ID;
    request.extended_id = false;
    request.dlc = dlc;

    request.data[0] = service;
    request.data[1] = byte1;
    request.data[2] = byte2;
    request.data[3] = byte3;

    return request;
}

static void test_did(
    uint16_t did,
    uint8_t expected_dlc,
    uint8_t expected_sid)
{
    can_message_t request;
    can_message_t response = {0};
    diagnostic_service_result_t result;

    request = create_request(
        0x22U,
        3U,
        (uint8_t)(did >> 8),
        (uint8_t)did,
        0U
    );

    result = diagnostic_service_process(&request, &response);

    capture_response(&response);

    record_result(
        result == DIAG_SERVICE_RESULT_OK &&
        response.identifier == DIAG_CAN_RESPONSE_ID &&
        response.extended_id == false &&
        response.dlc == expected_dlc &&
        response.data[0] == expected_sid
    );
}

static void test_active_dtc_and_clear(void)
{
    can_message_t request;
    can_message_t response = {0};
    diagnostic_service_result_t result;
    fault_record_t fault_record;
    diagnostic_code_t history_code;

    /*
     * Create a real active diagnostic fault.
     */
    record_result(
    ecu_application_process(110, 100) == DIAG_TEMP_HIGH
);

    /*
     * Confirm the occurrence count and history.
     */
    record_result(
        fault_manager_get(DIAG_TEMP_HIGH, &fault_record)
    );

    arm_diag_occurrence_before_clear =
        fault_record.occurrence_count;

    arm_diag_history_before_clear =
        fault_history_count();

    /*
     * Read active DTC: request 19 02.
     */
    request = create_request(
        0x19U, 2U, 0x02U, 0U, 0U
    );

    result = diagnostic_service_process(&request, &response);

    capture_response(&response);

    record_result(
        result == DIAG_SERVICE_RESULT_OK &&
        response.data[0] == 0x59U &&
        response.dlc == 6U &&
        response.identifier == DIAG_CAN_RESPONSE_ID
    );

    /*
     * Clear DTC: request 14 FF FF FF.
     */
    request = create_request(
        0x14U, 4U, 0xFFU, 0xFFU, 0xFFU
    );

    result = diagnostic_service_process(&request, &response);

    capture_response(&response);

    record_result(
        result == DIAG_SERVICE_RESULT_OK &&
        response.data[0] == 0x54U &&
        response.dlc == 1U
    );

    /*
     * Verify that the fault is no longer active.
     */
    record_result(
        fault_manager_get(DIAG_TEMP_HIGH, &fault_record)
    );

    arm_diag_active_after_clear =
        fault_record.active ? 1U : 0U;

    record_result(arm_diag_active_after_clear == 0U);

    /*
     * Verify occurrence count was preserved.
     */
    arm_diag_occurrence_after_clear =
        fault_record.occurrence_count;

    record_result(
        arm_diag_occurrence_after_clear ==
        arm_diag_occurrence_before_clear
    );

    /*
     * Verify historical records were preserved.
     */
    arm_diag_history_after_clear =
        fault_history_count();

    record_result(
        arm_diag_history_after_clear ==
        arm_diag_history_before_clear
    );

    record_result(
    arm_diag_history_before_clear > 0U &&
    fault_history_get(
        arm_diag_history_before_clear - 1U,
        &history_code
    )
);

record_result(history_code == DIAG_TEMP_HIGH);
}

static void test_negative_response(void)
{
    can_message_t request;
    can_message_t response = {0};
    diagnostic_service_result_t result;

    /*
     * Unsupported SID: request 99.
     */
    request = create_request(
        0x99U, 1U, 0U, 0U, 0U
    );

    result = diagnostic_service_process(&request, &response);

    capture_response(&response);

    record_result(
        result == DIAG_SERVICE_RESULT_PARSE_ERROR &&
        response.identifier == DIAG_CAN_RESPONSE_ID &&
        response.dlc == 3U &&
        response.data[0] == 0x7FU &&
        response.data[1] == 0x99U &&
        response.data[2] == DIAG_NRC_SERVICE_NOT_SUPPORTED
    );
}

int main(void)
{
    /*
     * Initialize ECU and simulated sensors once.
     */
    ecu_application_init();
    sensor_acquisition_init();

    arm_diag_test_passed = 0U;
    arm_diag_test_failed = 0U;

    /*
     * Establish deterministic sensor samples.
     */
    temperature_sensor_set_sample(90, true);
    speed_sensor_set_sample(100, true);

    /*
     * Put ECU into normal operating state.
     */
    record_result(
        ecu_application_process(90, 100) == DIAG_OK
    );

    arm_diag_final_state = (uint32_t)ecu_state_get();

    /*
     * Test all four supported DIDs.
     */
    test_did(0x0101U, 7U, 0x62U);
    test_did(0x0102U, 7U, 0x62U);
    test_did(0x0103U, 4U, 0x62U);
    test_did(0xF190U, 7U, 0x62U);

    /*
     * Test active DTC reading and clearing.
     */
    test_active_dtc_and_clear();

/*
 * Restore normal ECU operating conditions.
 */
record_result(
    ecu_application_process(90, 100) == DIAG_OK
);

/*
 * Test negative response handling.
 */
test_negative_response();

    /*
     * Publish final ECU state and completion flag.
     */
    arm_diag_final_state = (uint32_t)ecu_state_get();

    arm_diag_test_complete = 1U;

    /*
     * Keep firmware alive for GDB inspection.
     */
    while (1) {
        __asm volatile ("nop");
    }
}

#include <stdbool.h>
#include <stdint.h>

#include "../communication_interface/can_message.h"
#include "../communication_interface/isotp_transport.h"
#include "../diagnostic_service/diagnostic_isotp.h"
#include "../diagnostic_service/diagnostic_protocol.h"
#include "../fault_management/ecu_diagnostics.h"
#include "../fault_manager.h"

volatile uint32_t integrated_isotp_test_passed = 0U;
volatile uint32_t integrated_isotp_test_failed = 0U;
volatile uint32_t integrated_isotp_test_complete = 0U;

volatile uint32_t integrated_isotp_single_frame_verified = 0U;
volatile uint32_t integrated_isotp_first_frame_verified = 0U;
volatile uint32_t integrated_isotp_cf1_verified = 0U;
volatile uint32_t integrated_isotp_cf2_verified = 0U;
volatile uint32_t integrated_isotp_final_tx_state = 0U;

static void check_result(bool passed)
{
    if (passed)
    {
        integrated_isotp_test_passed++;
    }
    else
    {
        integrated_isotp_test_failed++;
    }
}

static can_message_t make_single_frame_request(
    uint8_t sid,
    uint8_t byte1,
    uint8_t byte2)
{
    can_message_t frame = {0};

    frame.identifier = DIAG_CAN_REQUEST_ID;
    frame.extended_id = false;
    frame.dlc = 4U;

    frame.data[0] = 0x03U;
    frame.data[1] = sid;
    frame.data[2] = byte1;
    frame.data[3] = byte2;

    return frame;
}

static can_message_t make_cts(void)
{
    can_message_t frame = {0};

    frame.identifier = DIAG_CAN_REQUEST_ID;
    frame.extended_id = false;
    frame.dlc = 3U;

    frame.data[0] = 0x30U;
    frame.data[1] = 0x00U;
    frame.data[2] = 0x00U;

    return frame;
}

void main(void)
{
    diagnostic_isotp_context_t context = {0};

    can_message_t request = {0};
    can_message_t flow_control = {0};
    can_message_t flow_response = {0};
    can_message_t response_frame = {0};

    bool flow_ready = false;
    bool response_ready = false;

    diagnostic_isotp_result_t result;

    diagnostic_isotp_init(&context);
    fault_manager_init();

    /*
     * Test 1: Negative diagnostic response through ISO-TP SF.
     * Unsupported SID 0x99 should return 7F 99 11.
     */
    request = make_single_frame_request(
        0x99U, 0x00U, 0x00U);

    result = diagnostic_isotp_process_request_frame(
        &context,
        &request,
        100U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    check_result(result == DIAG_ISOTP_RESULT_OK);
    check_result(response_ready && !flow_ready);

    check_result(
        response_frame.identifier == DIAG_CAN_RESPONSE_ID &&
        response_frame.dlc == 4U &&
        response_frame.data[0] == 0x03U &&
        response_frame.data[1] == 0x7FU &&
        response_frame.data[2] == 0x99U &&
        response_frame.data[3] == 0x11U);

    if (result == DIAG_ISOTP_RESULT_OK &&
        response_ready &&
        response_frame.dlc == 4U &&
        response_frame.data[0] == 0x03U &&
        response_frame.data[1] == 0x7FU &&
        response_frame.data[2] == 0x99U &&
        response_frame.data[3] == 0x11U)
    {
        integrated_isotp_single_frame_verified = 1U;
    }

    /*
     * Test 2: Create three active DTCs for multi-frame retrieval.
     */
    check_result(fault_manager_report(DIAG_TEMP_HIGH));
    check_result(fault_manager_report(DIAG_SPEED_HIGH));
    check_result(fault_manager_report(DIAG_WATCHDOG_TIMEOUT));

    /*
     * Test 3: Request active DTCs using service 0x19.
     * Expected response length: 3 + (3 * 4) = 15 bytes.
     */
    diagnostic_isotp_init(&context);

    request = make_single_frame_request(
        0x19U, 0x02U, 0x01U);

    result = diagnostic_isotp_process_request_frame(
        &context,
        &request,
        200U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    check_result(
        result == DIAG_ISOTP_RESULT_IN_PROGRESS &&
        response_ready &&
        !flow_ready);

    check_result(
        response_frame.identifier == DIAG_CAN_RESPONSE_ID &&
        response_frame.dlc == 8U &&
        response_frame.data[0] == 0x10U &&
        response_frame.data[1] == 0x0FU &&
        response_frame.data[2] == 0x59U &&
        response_frame.data[3] == 0x02U &&
        response_frame.data[4] == 0x01U);

    if (result == DIAG_ISOTP_RESULT_IN_PROGRESS &&
        response_ready &&
        response_frame.data[0] == 0x10U &&
        response_frame.data[1] == 0x0FU)
    {
        integrated_isotp_first_frame_verified = 1U;
    }

    /*
     * Test 4: Tester grants Continue To Send.
     */
    flow_control = make_cts();

    result = diagnostic_isotp_process_flow_control(
        &context,
        &flow_control,
        300U);

    check_result(result == DIAG_ISOTP_RESULT_IN_PROGRESS);
    check_result(
        context.tx.state == ISOTP_TX_SENDING_CONSECUTIVE);

    /*
     * Test 5: Retrieve the first Consecutive Frame.
     */
    result = diagnostic_isotp_get_next_response_frame(
        &context,
        300U,
        &response_frame);

    check_result(result == DIAG_ISOTP_RESULT_IN_PROGRESS);

    check_result(
        response_frame.identifier == DIAG_CAN_RESPONSE_ID &&
        response_frame.dlc == 8U &&
        response_frame.data[0] == 0x21U &&
        response_frame.data[1] == 0x01U &&
        response_frame.data[2] == 0xA1U &&
        response_frame.data[3] == 0x02U &&
        response_frame.data[4] == 0x01U &&
        response_frame.data[5] == 0x01U &&
        response_frame.data[6] == 0xA1U &&
        response_frame.data[7] == 0x07U);

    if (result == DIAG_ISOTP_RESULT_IN_PROGRESS &&
        response_frame.data[0] == 0x21U &&
        response_frame.data[1] == 0x01U &&
        response_frame.data[2] == 0xA1U)
    {
        integrated_isotp_cf1_verified = 1U;
    }

    /*
     * Test 6: Retrieve the final Consecutive Frame.
     */
    result = diagnostic_isotp_get_next_response_frame(
        &context,
        300U,
        &response_frame);

    check_result(result == DIAG_ISOTP_RESULT_OK);

    check_result(
        response_frame.identifier == DIAG_CAN_RESPONSE_ID &&
        response_frame.dlc == 8U &&
        response_frame.data[0] == 0x22U &&
        response_frame.data[1] == 0x01U);

    if (result == DIAG_ISOTP_RESULT_OK &&
        response_frame.data[0] == 0x22U &&
        response_frame.data[1] == 0x01U)
    {
        integrated_isotp_cf2_verified = 1U;
    }

    integrated_isotp_final_tx_state = (uint32_t)context.tx.state;

    check_result(context.tx.state == ISOTP_TX_IDLE);

    /*
     * Export completion only after all checks have executed.
     */
    integrated_isotp_test_complete = 1U;

    for (;;)
    {
        __asm volatile ("nop");
    }
}

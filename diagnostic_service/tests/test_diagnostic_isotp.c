#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "../diagnostic_isotp.h"
#include "../diagnostic_protocol.h"
#include "../diagnostic_data.h"
#include "../../fault_manager.h"
#include "../../communication_interface/can_message.h"

static unsigned int passed = 0U;
static unsigned int failed = 0U;

#define TEST(condition, description)                 \
    do                                                \
    {                                                 \
        if (condition)                                \
        {                                             \
            passed++;                                 \
            printf("[PASS] %s\n", description);       \
        }                                             \
        else                                          \
        {                                             \
            failed++;                                 \
            printf("[FAIL] %s (line %d)\n",            \
                   description, __LINE__);            \
        }                                             \
    } while (0)

static can_message_t make_request(
    uint8_t dlc,
    const uint8_t *data)
{
    can_message_t frame = {0};

    frame.identifier = DIAG_CAN_REQUEST_ID;
    frame.extended_id = false;
    frame.dlc = dlc;

    if (data != NULL && dlc <= CAN_CLASSIC_MAX_DATA)
    {
        memcpy(frame.data, data, dlc);
    }

    return frame;
}

static can_message_t make_cts(void)
{
    uint8_t data[8] = {
        0x30U, 0x00U, 0x00U, 0U, 0U, 0U, 0U, 0U
    };

    can_message_t frame = {0};

    frame.identifier = DIAG_CAN_REQUEST_ID;
    frame.extended_id = false;
    frame.dlc = 8U;
    memcpy(frame.data, data, sizeof(data));

    return frame;
}

int main(void)
{
    diagnostic_isotp_context_t context;

    can_message_t flow_response;
    can_message_t response_frame;

    bool flow_ready = false;
    bool response_ready = false;

    diagnostic_isotp_init(&context);
    fault_manager_init();

    /*
     * Test 1: Read ECU state DID using a Single Frame request.
     */
    uint8_t did_request_data[4] = {
        0x03U, 0x22U, 0x01U, 0x03U
    };

    can_message_t did_request =
        make_request(4U, did_request_data);

    diagnostic_isotp_result_t result =
        diagnostic_isotp_process_request_frame(
            &context,
            &did_request,
            100U,
            &flow_response,
            &flow_ready,
            &response_frame,
            &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_OK,
         "Single Frame diagnostic request is processed");

    TEST(!flow_ready && response_ready,
         "Single Frame response is immediately available");

    TEST(response_frame.identifier == DIAG_CAN_RESPONSE_ID &&
         response_frame.dlc == 5U &&
         response_frame.data[0] == 0x04U &&
         response_frame.data[1] == 0x62U &&
         response_frame.data[2] == 0x01U &&
         response_frame.data[3] == 0x03U,
         "ECU state DID response is correctly encapsulated");

    /*
     * Test 2: Multi-DTC request and ISO-TP First Frame response.
     */
    fault_manager_init();
    fault_manager_report(DIAG_TEMP_HIGH);
    fault_manager_report(DIAG_SPEED_HIGH);
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);

    uint8_t dtc_request_data[4] = {
        0x03U, 0x19U, 0x02U, 0x01U
    };

    can_message_t dtc_request =
        make_request(4U, dtc_request_data);

    result = diagnostic_isotp_process_request_frame(
        &context,
        &dtc_request,
        200U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_IN_PROGRESS,
         "Multi-DTC response starts ISO-TP transmission");

    TEST(response_ready &&
         response_frame.identifier == DIAG_CAN_RESPONSE_ID &&
         response_frame.dlc == 8U &&
         (response_frame.data[0] & 0xF0U) ==
             ISOTP_PCI_FIRST_FRAME &&
         response_frame.data[0] == 0x10U &&
         response_frame.data[1] == 15U,
         "Multi-DTC response generates 15-byte First Frame");

    /*
     * Test 3: Reject a new request while response TX is busy.
     */
    flow_ready = false;
    response_ready = false;

    result = diagnostic_isotp_process_request_frame(
        &context,
        &did_request,
        250U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_TX_BUSY &&
         !flow_ready && !response_ready &&
         context.tx.state == ISOTP_TX_WAIT_FLOW_CONTROL,
         "ECU rejects new diagnostic request while TX waits for CTS");

    /*
     * Test 4: Tester grants CTS and ECU transmits Consecutive Frames.
     */
    can_message_t cts = make_cts();

    result = diagnostic_isotp_process_flow_control(
        &context, &cts, 300U);

    TEST(result == DIAG_ISOTP_RESULT_IN_PROGRESS,
         "ECU accepts tester Flow Control CTS");

    result = diagnostic_isotp_get_next_response_frame(
        &context, 300U, &response_frame);

    TEST(result == DIAG_ISOTP_RESULT_IN_PROGRESS &&
         (response_frame.data[0] & 0x0FU) == 1U &&
         response_frame.dlc == 8U,
         "ECU sends first response Consecutive Frame");

    TEST(response_frame.data[1] == 0x01U &&
         response_frame.data[2] == 0xA1U,
         "First response CF preserves multi-DTC payload bytes");

    result = diagnostic_isotp_get_next_response_frame(
        &context, 300U, &response_frame);

    TEST(result == DIAG_ISOTP_RESULT_OK &&
         (response_frame.data[0] & 0x0FU) == 2U &&
         context.tx.state == ISOTP_TX_IDLE,
         "ECU sends final response CF and completes transmission");

      TEST(response_frame.data[1] == 0x01U &&
           response_frame.data[2] == 0x01U &&
           response_frame.data[3] == 0x00U,
         "Final response CF contains remaining DTC record bytes");

    /*
     * Test 4: Incoming multi-frame diagnostic request.
     */
    diagnostic_isotp_init(&context);

    uint8_t incoming_ff_data[8] = {
        0x10U, 0x08U, 0x22U, 0x01U,
        0x03U, 0xAAU, 0xBBU, 0xCCU
    };

    can_message_t incoming_ff =
        make_request(8U, incoming_ff_data);

    flow_ready = false;
    response_ready = false;

    result = diagnostic_isotp_process_request_frame(
        &context,
        &incoming_ff,
        500U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_IN_PROGRESS &&
         flow_ready && !response_ready &&
         flow_response.identifier == DIAG_CAN_RESPONSE_ID &&
         (flow_response.data[0] & 0x0FU) ==
             ISOTP_FLOW_STATUS_CTS,
         "Incoming First Frame triggers ECU Flow Control CTS");

    uint8_t incoming_cf_data[8] = {
        0x21U, 0xDDU, 0xEEU, 0U,
        0U, 0U, 0U, 0U
    };

    can_message_t incoming_cf =
        make_request(8U, incoming_cf_data);

    flow_ready = false;
    response_ready = false;

    result = diagnostic_isotp_process_request_frame(
        &context,
        &incoming_cf,
        600U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_OK &&
         !flow_ready && response_ready,
         "Incoming Consecutive Frame completes request processing");

    TEST(response_frame.identifier == DIAG_CAN_RESPONSE_ID &&
         response_frame.dlc == 4U &&
         response_frame.data[0] == 0x03U &&
         response_frame.data[1] == 0x7FU &&
         response_frame.data[2] == 0x22U &&
         response_frame.data[3] == 0x13U,
         "Reassembled request returns incorrect-length negative response");

    /*
     * Test 5: Unsupported DTC status mask returns NRC 0x31.
     */
    diagnostic_isotp_init(&context);

    uint8_t invalid_mask_data[4] = {
        0x03U, 0x19U, 0x02U, 0x02U
    };

    can_message_t invalid_mask_request =
        make_request(4U, invalid_mask_data);

    flow_ready = false;
    response_ready = false;

    result = diagnostic_isotp_process_request_frame(
        &context,
        &invalid_mask_request,
        650U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_OK && response_ready,
         "Unsupported DTC status mask produces an immediate response");

    TEST(response_frame.identifier == DIAG_CAN_RESPONSE_ID &&
         response_frame.dlc == 4U &&
         response_frame.data[0] == 0x03U &&
         response_frame.data[1] == 0x7FU &&
         response_frame.data[2] == 0x19U &&
         response_frame.data[3] == 0x31U,
         "Unsupported DTC status mask returns NRC 0x31 over ISO-TP");

    /*
     * Test 6: RX timeout resets an incomplete incoming transfer.
     */
    diagnostic_isotp_init(&context);

    uint8_t timeout_ff_data[8] = {
        0x10U, 0x0CU, 0x01U, 0x02U,
        0x03U, 0x04U, 0x05U, 0x06U
    };

    can_message_t timeout_ff =
        make_request(8U, timeout_ff_data);

    flow_ready = false;
    response_ready = false;

    result = diagnostic_isotp_process_request_frame(
        &context,
        &timeout_ff,
        1000U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_IN_PROGRESS &&
         context.rx.state == ISOTP_RX_RECEIVING,
         "RX timeout test starts an incomplete transfer");

    diagnostic_isotp_check_timeouts(&context, 1001001U);

    TEST(context.rx.state == ISOTP_RX_IDLE,
         "RX timeout resets incomplete receive context");

    /*
     * Test 7: TX timeout resets an incomplete outgoing transfer.
     */
    diagnostic_isotp_init(&context);

    fault_manager_init();
    fault_manager_report(DIAG_TEMP_HIGH);
    fault_manager_report(DIAG_SPEED_HIGH);
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);

    result = diagnostic_isotp_process_request_frame(
        &context,
        &dtc_request,
        2000U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_IN_PROGRESS &&
         context.tx.state == ISOTP_TX_WAIT_FLOW_CONTROL,
         "TX timeout test starts an incomplete response");

    diagnostic_isotp_check_timeouts(&context, 1002001U);

    TEST(context.tx.state == ISOTP_TX_IDLE,
         "TX timeout resets incomplete transmit context");

    /*
     * Test 8: Reject an unsupported Flow Control status.
     */
    diagnostic_isotp_init(&context);

    fault_manager_init();
    fault_manager_report(DIAG_TEMP_HIGH);
    fault_manager_report(DIAG_SPEED_HIGH);
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);

    result = diagnostic_isotp_process_request_frame(
        &context,
        &dtc_request,
        3000U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_IN_PROGRESS &&
         context.tx.state == ISOTP_TX_WAIT_FLOW_CONTROL,
         "Invalid Flow Status test starts a pending response");

    can_message_t invalid_flow_status = make_cts();
    invalid_flow_status.data[0] = 0x33U;

    result = diagnostic_isotp_process_flow_control(
        &context,
        &invalid_flow_status,
        3100U);

    TEST(result == DIAG_ISOTP_RESULT_TRANSPORT_ERROR,
         "Diagnostic integration rejects unsupported Flow Status");

    TEST(context.tx.state == ISOTP_TX_WAIT_FLOW_CONTROL,
         "Invalid Flow Status preserves pending TX context");

    /*
     * Test 9: Reject Flow Control frames with insufficient DLC.
     */
    diagnostic_isotp_init(&context);

    fault_manager_init();
    fault_manager_report(DIAG_TEMP_HIGH);
    fault_manager_report(DIAG_SPEED_HIGH);
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);

    result = diagnostic_isotp_process_request_frame(
        &context,
        &dtc_request,
        4000U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_IN_PROGRESS &&
         context.tx.state == ISOTP_TX_WAIT_FLOW_CONTROL,
         "Short Flow Control test starts a pending response");

    can_message_t short_flow_control = make_cts();
    short_flow_control.dlc = 2U;

    result = diagnostic_isotp_process_flow_control(
        &context,
        &short_flow_control,
        4100U);

    TEST(result == DIAG_ISOTP_RESULT_TRANSPORT_ERROR,
         "Diagnostic integration rejects Flow Control DLC below three");

    TEST(context.tx.state == ISOTP_TX_WAIT_FLOW_CONTROL,
         "Short Flow Control frame preserves pending TX context");

    /*
     * Test 10: Reject Flow Control frames with an unexpected CAN ID.
     */
    diagnostic_isotp_init(&context);

    can_message_t invalid_cts = make_cts();
    invalid_cts.identifier = 0x500U;

    result = diagnostic_isotp_process_flow_control(
        &context,
        &invalid_cts,
        700U);

    TEST(result == DIAG_ISOTP_RESULT_INVALID_CAN_ID,
         "Diagnostic integration rejects invalid Flow Control CAN ID");

    /*
     * Test 6: Reject frames addressed to another CAN identifier.
     */
    diagnostic_isotp_init(&context);

    can_message_t invalid_request = did_request;
    invalid_request.identifier = 0x500U;

    result = diagnostic_isotp_process_request_frame(
        &context,
        &invalid_request,
        400U,
        &flow_response,
        &flow_ready,
        &response_frame,
        &response_ready);

    TEST(result == DIAG_ISOTP_RESULT_INVALID_CAN_ID,
         "Diagnostic integration rejects unexpected request CAN ID");

    printf("\n========================================\n");
    printf("Diagnostic ISO-TP Integration Results\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("Total:  %u\n", passed + failed);
    printf("========================================\n");

    return (failed == 0U) ? 0 : 1;
}

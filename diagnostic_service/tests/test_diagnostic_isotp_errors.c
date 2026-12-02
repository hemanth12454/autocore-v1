/*
 * AutoCore V1 - diagnostic ISO-TP adapter error-path tests.
 *
 * Added during the manuscript revision (2 Dec 2026). Exercises argument
 * checks, malformed transport frames, a request arriving while a
 * segmented response is still being sent (TX busy), and flow-control /
 * next-frame calls in the wrong state. Production code is unchanged.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "../diagnostic_isotp.h"
#include "../diagnostic_protocol.h"
#include "../../fault_manager.h"

static uint32_t passed = 0U;
static uint32_t failed = 0U;

#define TEST(condition, name)                  \
    do                                          \
    {                                           \
        if (condition)                          \
        {                                       \
            passed++;                           \
            printf("[PASS] %s\n", name);        \
        }                                       \
        else                                    \
        {                                       \
            failed++;                           \
            printf("[FAIL] %s\n", name);        \
        }                                       \
    } while (0)

static can_message_t frame(uint32_t id, uint8_t dlc, const uint8_t *d)
{
    can_message_t m = {0};
    m.identifier = id;
    m.extended_id = false;
    m.dlc = dlc;
    memcpy(m.data, d, dlc);
    return m;
}

int main(void)
{
    diagnostic_isotp_context_t ctx;
    can_message_t fc, out, next;
    bool fc_ready = false, out_ready = false;
    diagnostic_isotp_result_t r;

    /* Argument checks */
    diagnostic_isotp_init(NULL);
    diagnostic_isotp_check_timeouts(NULL, 0U);
    TEST(true, "init and timeout check accept NULL context without fault");

    diagnostic_isotp_init(&ctx);
    const uint8_t sf_req[] = {0x03U, 0x19U, 0x02U, 0x01U};
    can_message_t req = frame(DIAG_CAN_REQUEST_ID, 4U, sf_req);

    TEST(diagnostic_isotp_process_request_frame(NULL, &req, 0U, &fc, &fc_ready, &out, &out_ready)
         == DIAG_ISOTP_RESULT_INVALID_ARGUMENT, "Request: NULL context rejected");
    TEST(diagnostic_isotp_process_request_frame(&ctx, NULL, 0U, &fc, &fc_ready, &out, &out_ready)
         == DIAG_ISOTP_RESULT_INVALID_ARGUMENT, "Request: NULL frame rejected");
    TEST(diagnostic_isotp_process_request_frame(&ctx, &req, 0U, &fc, &fc_ready, NULL, &out_ready)
         == DIAG_ISOTP_RESULT_INVALID_ARGUMENT, "Request: NULL response frame rejected");
    TEST(diagnostic_isotp_process_flow_control(NULL, &req, 0U)
         == DIAG_ISOTP_RESULT_INVALID_ARGUMENT, "Flow control: NULL context rejected");
    TEST(diagnostic_isotp_process_flow_control(&ctx, NULL, 0U)
         == DIAG_ISOTP_RESULT_INVALID_ARGUMENT, "Flow control: NULL frame rejected");
    TEST(diagnostic_isotp_get_next_response_frame(NULL, 0U, &next)
         == DIAG_ISOTP_RESULT_INVALID_ARGUMENT, "Next frame: NULL context rejected");
    TEST(diagnostic_isotp_get_next_response_frame(&ctx, 0U, NULL)
         == DIAG_ISOTP_RESULT_INVALID_ARGUMENT, "Next frame: NULL output rejected");

    /* Wrong-state calls */
    const uint8_t fc_cts[] = {0x30U, 0x00U, 0x00U};
    can_message_t fc_frame = frame(DIAG_CAN_REQUEST_ID, 3U, fc_cts);
    TEST(diagnostic_isotp_process_flow_control(&ctx, &fc_frame, 0U)
         == DIAG_ISOTP_RESULT_TRANSPORT_ERROR, "Flow control while idle is a transport error");
    TEST(diagnostic_isotp_get_next_response_frame(&ctx, 0U, &next)
         == DIAG_ISOTP_RESULT_TRANSPORT_ERROR, "Next frame while idle is a transport error");

    /* Malformed transport frame: single frame declaring zero length */
    const uint8_t bad_sf[] = {0x00U, 0x19U};
    can_message_t bad = frame(DIAG_CAN_REQUEST_ID, 2U, bad_sf);
    r = diagnostic_isotp_process_request_frame(&ctx, &bad, 0U, &fc, &fc_ready, &out, &out_ready);
    TEST(r == DIAG_ISOTP_RESULT_TRANSPORT_ERROR, "Zero-length single frame is a transport error");

    /* Start a segmented response (three active DTCs -> 15-byte payload) */
    fault_manager_init();
    (void)fault_manager_report(DIAG_TEMP_HIGH);
    (void)fault_manager_report(DIAG_SPEED_HIGH);
    (void)fault_manager_report(DIAG_WATCHDOG_TIMEOUT);
    diagnostic_isotp_init(&ctx);
    r = diagnostic_isotp_process_request_frame(&ctx, &req, 0U, &fc, &fc_ready, &out, &out_ready);
    TEST(r == DIAG_ISOTP_RESULT_IN_PROGRESS && out_ready && (out.data[0] & 0xF0U) == 0x10U,
         "Three-DTC response starts with a first frame");

    /* A new request while the response is still being sent */
    r = diagnostic_isotp_process_request_frame(&ctx, &req, 10U, &fc, &fc_ready, &out, &out_ready);
    TEST(r == DIAG_ISOTP_RESULT_TX_BUSY && !out_ready,
         "New request during a segmented response is rejected as TX busy");

    /* Flow control on the wrong identifier */
    can_message_t fc_wrong = frame(0x123U, 3U, fc_cts);
    TEST(diagnostic_isotp_process_flow_control(&ctx, &fc_wrong, 20U)
         == DIAG_ISOTP_RESULT_INVALID_CAN_ID, "Flow control on a foreign CAN ID is rejected");

    printf("\n----------------------------------------\n");
    printf("Diagnostic ISO-TP Error-Path Test Results\n");
    printf("Passed: %u\n", (unsigned)passed);
    printf("Failed: %u\n", (unsigned)failed);
    printf("----------------------------------------\n");
    return failed == 0U ? 0 : 1;
}

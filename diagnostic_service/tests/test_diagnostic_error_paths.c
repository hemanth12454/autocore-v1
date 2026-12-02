/*
 * AutoCore V1 - diagnostic service error-path tests.
 *
 * Added during the manuscript revision (2 Dec 2026) to exercise the
 * negative-response, NRC-mapping and argument/buffer checks of both the
 * CAN single-frame API (diagnostic_service_process) and the payload API
 * (diagnostic_service_process_payload) that the existing suites did not
 * reach. Production code is unchanged.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "../diagnostic_service.h"
#include "../diagnostic_dtc.h"
#include "../../fault_manager.h"
#include "../../sensor_acquisition/temperature_sensor.h"
#include "../../sensor_acquisition/speed_sensor.h"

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

static can_message_t make_request(uint8_t dlc, uint8_t b0, uint8_t b1,
                                  uint8_t b2, uint8_t b3)
{
    can_message_t m = {0};
    m.identifier = DIAG_CAN_REQUEST_ID;
    m.extended_id = false;
    m.dlc = dlc;
    m.data[0] = b0; m.data[1] = b1; m.data[2] = b2; m.data[3] = b3;
    return m;
}

static bool is_nrc(const uint8_t *p, uint16_t len, uint8_t sid, uint8_t nrc)
{
    return len == 3U && p[0] == 0x7FU && p[1] == sid && p[2] == nrc;
}

static void reset_state(void)
{
    fault_manager_init();
    temperature_sensor_init();
    speed_sensor_init();
    temperature_sensor_set_sample(25, true);
    speed_sensor_set_sample(60, true);
}

/* ---------------- payload API ---------------- */
static void test_payload_api(void)
{
    uint8_t rsp[64];
    uint16_t len = 0U;
    diagnostic_service_result_t r;

    reset_state();

    {
        uint8_t req[] = {0x22U, 0x01U, 0x01U};
        r = diagnostic_service_process_payload(NULL, 3U, rsp, sizeof rsp, &len);
        TEST(r == DIAG_SERVICE_RESULT_INVALID_ARGUMENT, "Payload: NULL request rejected");
        r = diagnostic_service_process_payload(req, 3U, NULL, sizeof rsp, &len);
        TEST(r == DIAG_SERVICE_RESULT_INVALID_ARGUMENT, "Payload: NULL response buffer rejected");
        r = diagnostic_service_process_payload(req, 3U, rsp, sizeof rsp, NULL);
        TEST(r == DIAG_SERVICE_RESULT_INVALID_ARGUMENT, "Payload: NULL length pointer rejected");
    }

    {   /* longer than one classic CAN payload -> 7F SID 13 */
        uint8_t req[9] = {0x22U, 0x01U, 0x01U, 0, 0, 0, 0, 0, 0};
        memset(rsp, 0, sizeof rsp);
        r = diagnostic_service_process_payload(req, 9U, rsp, sizeof rsp, &len);
        TEST(r == DIAG_SERVICE_RESULT_PARSE_ERROR && is_nrc(rsp, len, 0x22U, 0x13U),
             "Payload: over-length request gives 7F 22 13");
        r = diagnostic_service_process_payload(req, 9U, rsp, 2U, &len);
        TEST(r == DIAG_SERVICE_RESULT_BUFFER_TOO_SMALL && len == 3U,
             "Payload: over-length NRC with 2-byte buffer reports BUFFER_TOO_SMALL");
    }

    {   /* unsupported service -> 7F 99 11 */
        uint8_t req[] = {0x99U, 0x00U};
        memset(rsp, 0, sizeof rsp);
        r = diagnostic_service_process_payload(req, 2U, rsp, sizeof rsp, &len);
        TEST(r == DIAG_SERVICE_RESULT_PARSE_ERROR && is_nrc(rsp, len, 0x99U, 0x11U),
             "Payload: unsupported service gives 7F 99 11");
        r = diagnostic_service_process_payload(req, 2U, rsp, 2U, &len);
        TEST(r == DIAG_SERVICE_RESULT_BUFFER_TOO_SMALL && len == 3U,
             "Payload: parse NRC with 2-byte buffer reports BUFFER_TOO_SMALL");
    }

    {   /* wrong length 0x22 -> 7F 22 13 */
        uint8_t req[] = {0x22U, 0x01U};
        r = diagnostic_service_process_payload(req, 2U, rsp, sizeof rsp, &len);
        TEST(r == DIAG_SERVICE_RESULT_PARSE_ERROR && is_nrc(rsp, len, 0x22U, 0x13U),
             "Payload: short 0x22 request gives 7F 22 13");
    }

    {   /* unsupported DID -> 7F 22 31 */
        uint8_t req[] = {0x22U, 0x12U, 0x34U};
        r = diagnostic_service_process_payload(req, 3U, rsp, sizeof rsp, &len);
        TEST(is_nrc(rsp, len, 0x22U, 0x31U),
             "Payload: unsupported DID gives 7F 22 31");
    }

    {   /* sensor unavailable -> 7F 22 22 */
        uint8_t req[] = {0x22U, 0x01U, 0x01U};
        temperature_sensor_set_sample(25, false);
        r = diagnostic_service_process_payload(req, 3U, rsp, sizeof rsp, &len);
        TEST(is_nrc(rsp, len, 0x22U, 0x22U),
             "Payload: unavailable temperature sensor gives 7F 22 22");
        temperature_sensor_set_sample(25, true);
        speed_sensor_set_sample(60, false);
        uint8_t req2[] = {0x22U, 0x01U, 0x02U};
        r = diagnostic_service_process_payload(req2, 3U, rsp, sizeof rsp, &len);
        TEST(is_nrc(rsp, len, 0x22U, 0x22U),
             "Payload: unavailable speed sensor gives 7F 22 22");
        speed_sensor_set_sample(60, true);
    }

    {   /* positive 0x22 with too small buffer */
        uint8_t req[] = {0x22U, 0x01U, 0x01U};
        r = diagnostic_service_process_payload(req, 3U, rsp, 3U, &len);
        TEST(r == DIAG_SERVICE_RESULT_BUFFER_TOO_SMALL && len == 7U,
             "Payload: 0x22 positive response with 3-byte buffer reports BUFFER_TOO_SMALL");
    }

    {   /* 0x14 via payload API clears active faults */
        fault_record_t rec;
        uint8_t req[] = {0x14U, 0xFFU, 0xFFU, 0xFFU};
        (void)fault_manager_report(DIAG_TEMP_HIGH);
        (void)fault_manager_report(DIAG_SPEED_SENSOR_FAILURE);
        r = diagnostic_service_process_payload(req, 4U, rsp, sizeof rsp, &len);
        TEST(r == DIAG_SERVICE_RESULT_OK && len == 1U && rsp[0] == 0x54U,
             "Payload: 0x14 returns positive response 54");
        TEST(fault_manager_get(DIAG_TEMP_HIGH, &rec) && !rec.active && rec.occurrence_count == 1U,
             "Payload: 0x14 deactivates fault and keeps occurrence count");
    }

    {   /* 0x19 with unsupported status mask -> 7F 19 31 */
        uint8_t req[] = {0x19U, 0x02U, 0x02U};
        r = diagnostic_service_process_payload(req, 3U, rsp, sizeof rsp, &len);
        TEST(is_nrc(rsp, len, 0x19U, 0x31U),
             "Payload: unsupported status mask gives 7F 19 31");
    }

    {   /* 0x19 with no active DTC */
        uint8_t req[] = {0x19U, 0x02U, 0x01U};
        fault_manager_init();
        r = diagnostic_service_process_payload(req, 3U, rsp, sizeof rsp, &len);
        TEST(r == DIAG_SERVICE_RESULT_OK && len == 3U &&
             rsp[0] == 0x59U && rsp[1] == 0x02U && rsp[2] == 0x01U,
             "Payload: 0x19 with no active DTC returns 59 02 01 and no records");
    }
}

/* ---------------- CAN single-frame API ---------------- */
static void test_can_api(void)
{
    can_message_t req, rsp;
    diagnostic_service_result_t r;

    reset_state();

    TEST(diagnostic_service_process(NULL, &rsp) == DIAG_SERVICE_RESULT_INVALID_ARGUMENT,
         "CAN: NULL request rejected");
    req = make_request(3U, 0x22U, 0x01U, 0x01U, 0U);
    TEST(diagnostic_service_process(&req, NULL) == DIAG_SERVICE_RESULT_INVALID_ARGUMENT,
         "CAN: NULL response rejected");
    TEST(!diagnostic_service_build_negative_response(0x22U, DIAG_NRC_REQUEST_OUT_OF_RANGE, NULL),
         "CAN: negative-response builder rejects NULL output");

    req = make_request(2U, 0x99U, 0x00U, 0U, 0U);
    memset(&rsp, 0, sizeof rsp);
    r = diagnostic_service_process(&req, &rsp);
    TEST(r == DIAG_SERVICE_RESULT_PARSE_ERROR && rsp.dlc == 3U && rsp.data[0] == 0x7FU &&
         rsp.data[1] == 0x99U && rsp.data[2] == 0x11U && rsp.identifier == DIAG_CAN_RESPONSE_ID,
         "CAN: unsupported service gives 7F 99 11 on 0x608");

    req = make_request(3U, 0x22U, 0x12U, 0x34U, 0U);
    r = diagnostic_service_process(&req, &rsp);
    TEST(r == DIAG_SERVICE_RESULT_PARSE_ERROR && rsp.data[0] == 0x7FU &&
         rsp.data[1] == 0x22U && rsp.data[2] == 0x31U,
         "CAN: unsupported DID gives 7F 22 31");

    temperature_sensor_set_sample(25, false);
    req = make_request(3U, 0x22U, 0x01U, 0x01U, 0U);
    r = diagnostic_service_process(&req, &rsp);
    TEST(r == DIAG_SERVICE_RESULT_PARSE_ERROR && rsp.data[0] == 0x7FU &&
         rsp.data[1] == 0x22U && rsp.data[2] == 0x22U,
         "CAN: unavailable sensor gives 7F 22 22");
    temperature_sensor_set_sample(25, true);

    fault_manager_init();
    req = make_request(3U, 0x19U, 0x02U, 0x01U, 0U);
    r = diagnostic_service_process(&req, &rsp);
    TEST(rsp.data[0] == 0x7FU && rsp.data[1] == 0x19U && rsp.data[2] == 0x22U,
         "CAN: 0x19 with no active DTC gives 7F 19 22");
}

int main(void)
{
    test_payload_api();
    test_can_api();

    printf("\n----------------------------------------\n");
    printf("Diagnostic Error-Path Test Results\n");
    printf("Passed: %u\n", (unsigned)passed);
    printf("Failed: %u\n", (unsigned)failed);
    printf("----------------------------------------\n");
    return failed == 0U ? 0 : 1;
}

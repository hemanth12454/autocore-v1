
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "../diagnostic_service.h"
#include "../diagnostic_protocol.h"
#include "../diagnostic_request.h"
#include "../diagnostic_dtc.h"
#include "../../fault_manager.h"
#include "../../fault_history.h"
#include "../../communication_interface/can_message.h"

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name, condition)                    \
    do                                           \
    {                                            \
        if (condition)                           \
        {                                        \
            printf("[PASS] %s\n", name);         \
            tests_passed++;                      \
        }                                        \
        else                                     \
        {                                        \
            printf("[FAIL] %s\n", name);         \
            tests_failed++;                      \
        }                                        \
    } while (0)

static can_message_t create_clear_request(void)
{
    can_message_t request = {0};

    request.identifier = DIAG_CAN_REQUEST_ID;
    request.extended_id = false;
    request.dlc = 4U;

    request.data[0] = DIAG_SERVICE_CLEAR_DTC;
    request.data[1] = 0xFFU;
    request.data[2] = 0xFFU;
    request.data[3] = 0xFFU;

    return request;
}

static void test_clear_dtc_response(void)
{
    fault_manager_init();

    fault_manager_report(DIAG_TEMP_HIGH);

    can_message_t request = create_clear_request();
    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("Clear DTC service result",
         result == DIAG_SERVICE_RESULT_OK);

    TEST("Clear response CAN identifier",
         response.identifier == DIAG_CAN_RESPONSE_ID);

    TEST("Clear response is standard CAN",
         response.extended_id == false);

    TEST("Clear response DLC",
         response.dlc == 1U);

    TEST("Clear response positive SID",
         response.data[0] == 0x54U);

    TEST("Clear response is valid CAN message",
         can_message_is_valid(&response));
}

static void test_all_active_faults_cleared(void)
{
    fault_manager_init();

    fault_manager_report(DIAG_TEMP_HIGH);
    fault_manager_report(DIAG_SPEED_HIGH);
    fault_manager_report(DIAG_TEMP_INVALID);

    can_message_t request = create_clear_request();
    can_message_t response = {0};

    diagnostic_service_process(&request, &response);

    fault_record_t temperature_record;
    fault_record_t speed_record;
    fault_record_t invalid_record;

    bool temperature_ok =
        fault_manager_get(DIAG_TEMP_HIGH, &temperature_record);

    bool speed_ok =
        fault_manager_get(DIAG_SPEED_HIGH, &speed_record);

    bool invalid_ok =
        fault_manager_get(DIAG_TEMP_INVALID, &invalid_record);

    TEST("Temperature fault cleared",
         temperature_ok && !temperature_record.active);

    TEST("Speed fault cleared",
         speed_ok && !speed_record.active);

    TEST("Invalid temperature fault cleared",
         invalid_ok && !invalid_record.active);
}

static void test_occurrence_counts_preserved(void)
{
    fault_manager_init();

    fault_manager_report(DIAG_TEMP_HIGH);
    fault_manager_report(DIAG_TEMP_HIGH);
    fault_manager_report(DIAG_SPEED_HIGH);

    fault_record_t before_temperature;
    fault_record_t before_speed;

    fault_manager_get(DIAG_TEMP_HIGH, &before_temperature);
    fault_manager_get(DIAG_SPEED_HIGH, &before_speed);

    can_message_t request = create_clear_request();
    can_message_t response = {0};

    diagnostic_service_process(&request, &response);

    fault_record_t after_temperature;
    fault_record_t after_speed;

    fault_manager_get(DIAG_TEMP_HIGH, &after_temperature);
    fault_manager_get(DIAG_SPEED_HIGH, &after_speed);

    TEST("Temperature occurrence count preserved",
         before_temperature.occurrence_count ==
         after_temperature.occurrence_count &&
         after_temperature.occurrence_count == 2U);

    TEST("Speed occurrence count preserved",
         before_speed.occurrence_count ==
         after_speed.occurrence_count &&
         after_speed.occurrence_count == 1U);
}

static void test_watchdog_dtc_clear(void)
{
    fault_manager_init();

    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);

    fault_record_t before = {0};
    fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &before);

    can_message_t request = create_clear_request();
    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    fault_record_t after = {0};
    bool retrieved =
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &after);

    TEST("Watchdog clear service succeeds",
         result == DIAG_SERVICE_RESULT_OK &&
         response.data[0] == 0x54U);

    TEST("Watchdog fault becomes inactive",
         retrieved && !after.active);

    TEST("Watchdog occurrence count preserved after clear",
         before.occurrence_count == 2U &&
         after.occurrence_count == before.occurrence_count);

    diagnostic_dtc_record_t dtc_record = {0};
    uint32_t active_count = 99U;

    TEST("Cleared watchdog no longer appears as active DTC",
         diagnostic_dtc_read_active(&dtc_record, &active_count)
             == DIAG_DTC_NO_ACTIVE_FAULT &&
         active_count == 0U);
}

static void test_fault_history_preserved(void)
{
    fault_manager_init();
    fault_history_init();

    fault_history_record(DIAG_TEMP_HIGH);
    fault_history_record(DIAG_SPEED_HIGH);
    fault_history_record(DIAG_TEMP_INVALID);

    uint32_t count_before = fault_history_count();

    can_message_t request = create_clear_request();
    can_message_t response = {0};

    diagnostic_service_process(&request, &response);

    uint32_t count_after = fault_history_count();

    TEST("Historical record count preserved",
         count_before == count_after && count_after == 3U);

    diagnostic_code_t first;
    diagnostic_code_t second;
    diagnostic_code_t third;

    bool first_ok = fault_history_get(0U, &first);
    bool second_ok = fault_history_get(1U, &second);
    bool third_ok = fault_history_get(2U, &third);

    TEST("First historical record preserved",
         first_ok && first == DIAG_TEMP_HIGH);

    TEST("Second historical record preserved",
         second_ok && second == DIAG_SPEED_HIGH);

    TEST("Third historical record preserved",
         third_ok && third == DIAG_TEMP_INVALID);
}

int main(void)
{
    printf("\n");
    printf("========================================\n");
    printf(" CLEAR DIAGNOSTIC INFORMATION TESTS\n");
    printf("========================================\n\n");

    test_clear_dtc_response();
    test_all_active_faults_cleared();
    test_occurrence_counts_preserved();
    test_watchdog_dtc_clear();
    test_fault_history_preserved();

    printf("\n========================================\n");
    printf("Tests passed: %d\n", tests_passed);
    printf("Tests failed: %d\n", tests_failed);
    printf("========================================\n");

    return (tests_failed == 0) ? 0 : 1;
}

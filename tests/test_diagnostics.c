#include <stdio.h>
#include <string.h>
#include "ecu_diagnostics.h"

int main(void)
{
    struct {
        int temperature;
        int speed;
        diagnostic_code_t expected;
        const char *name;
    } tests[] = {
        {85, 60, DIAG_OK, "Normal operation"},
        {-40, 60, DIAG_OK, "Minimum valid temperature"},
        {-41, 60, DIAG_TEMP_INVALID, "Temperature below minimum"},
        {99, 60, DIAG_OK, "Temperature below warning threshold"},
        {100, 60, DIAG_TEMP_HIGH, "Temperature at warning threshold"},
        {150, 60, DIAG_TEMP_HIGH, "Maximum valid temperature"},
        {151, 60, DIAG_TEMP_INVALID, "Temperature above maximum"},
        {85, 0, DIAG_OK, "Zero speed"},
        {85, -1, DIAG_SPEED_INVALID, "Negative speed"},
        {85, 120, DIAG_OK, "Speed at warning threshold"},
        {85, 121, DIAG_SPEED_HIGH, "Speed above warning threshold"},
        {85, 300, DIAG_SPEED_HIGH, "Maximum valid speed"},
        {85, 301, DIAG_SPEED_INVALID, "Speed above maximum"},
        {200, 60, DIAG_TEMP_INVALID, "Invalid temperature"},
        {85, 301, DIAG_SPEED_INVALID, "Invalid speed"},
        {200, 301, DIAG_TEMP_INVALID,
         "Both invalid: temperature priority"}
    };

    struct {
        diagnostic_code_t code;
        const char *expected;
        const char *name;
    } message_tests[] = {
        {DIAG_OK, "Normal operation", "DIAG_OK message"},
        {DIAG_TEMP_HIGH, "Engine temperature warning", "DIAG_TEMP_HIGH message"},
        {DIAG_SPEED_HIGH, "Vehicle speed warning", "DIAG_SPEED_HIGH message"},
        {DIAG_TEMP_INVALID, "Invalid temperature reading", "DIAG_TEMP_INVALID message"},
        {DIAG_SPEED_INVALID, "Invalid speed reading", "DIAG_SPEED_INVALID message"},
        {DIAG_TEMP_SENSOR_FAILURE, "Temperature sensor unavailable", "Temperature sensor failure message"},
        {DIAG_SPEED_SENSOR_FAILURE, "Speed sensor unavailable", "Speed sensor failure message"},
        {DIAG_WATCHDOG_TIMEOUT, "Watchdog timeout detected", "Watchdog timeout message"},
        {(diagnostic_code_t)999, "Unknown diagnostic code", "Unknown diagnostic code default"}
    };

    int total = 0;
    int passed = 0;
    int failed = 0;

    for (unsigned int i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        diagnostic_code_t actual =
            diagnose_vehicle(tests[i].temperature, tests[i].speed);

        total++;

        if (actual == tests[i].expected) {
            printf("PASS: %s\n", tests[i].name);
            passed++;
        } else {
            printf("FAIL: %s (expected %d, got %d)\n",
                   tests[i].name, (int)tests[i].expected, (int)actual);
            failed++;
        }
    }

    for (unsigned int i = 0;
         i < sizeof(message_tests) / sizeof(message_tests[0]); i++) {
        const char *actual = diagnostic_message(message_tests[i].code);

        total++;

        if (actual != NULL &&
            strcmp(actual, message_tests[i].expected) == 0) {
            printf("PASS: %s\n", message_tests[i].name);
            passed++;
        } else {
            printf("FAIL: %s\n", message_tests[i].name);
            failed++;
        }
    }

    printf("\nDiagnostic test results: %d passed, %d failed (total %d)\n",
           passed, failed, total);

    return failed == 0 ? 0 : 1;
}

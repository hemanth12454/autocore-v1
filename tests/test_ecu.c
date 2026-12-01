
#include <stdio.h>
#include <stdint.h>

/* ECU states */
typedef enum {
    ECU_NORMAL = 0,
    ECU_WARNING = 1,
    ECU_FAULT = 2
} ecu_state_t;

/* Function under test */
ecu_state_t check_vehicle(int32_t temperature_c,
                          int32_t speed_kmh);

/* Test-case structure */
typedef struct {
    int32_t temperature;
    int32_t speed;
    ecu_state_t expected;
    const char *name;
} test_case_t;

int main(void)
{
    test_case_t tests[] = {
         {100, 301, ECU_FAULT,   "Temperature warning with invalid speed"},
         {151, 130, ECU_FAULT,   "High temperature and high speed"},
         {-41, 301, ECU_FAULT,   "Both inputs below and above valid ranges"},
         {99,  120, ECU_NORMAL,  "Maximum normal operating values"},
         {100, 0,   ECU_WARNING, "Temperature warning at zero speed"},
         {0,   121, ECU_WARNING, "Speed warning at zero temperature"},
         {150, 120, ECU_WARNING, "Maximum temperature and speed limit"},
         {-40, 120, ECU_NORMAL,  "Minimum temperature at speed limit"},
         {85,  300, ECU_WARNING, "Maximum valid speed"},
         {150, 300, ECU_WARNING, "Both inputs at maximum valid values"},
         {0,    0,   ECU_NORMAL,  "Zero temperature and speed"},
         {25,   40,  ECU_NORMAL,  "Normal city driving"},
         {90,   100, ECU_NORMAL,  "Normal highway driving"},
         {99,   119, ECU_NORMAL,  "Values just below warning limits"},
         {100,  120, ECU_WARNING, "Both values at warning limits"},
         {120,  80,  ECU_WARNING, "High engine temperature"},
         {85,   150, ECU_WARNING, "High speed within valid range"},
         {-40,  60,  ECU_NORMAL,  "Minimum valid temperature"},
         {150,  60,  ECU_WARNING, "Maximum valid temperature"},
         {-41,  60,  ECU_FAULT,   "Temperature below valid range"},
         {151,  60,  ECU_FAULT,   "Temperature above valid range"},
         {85,   -1,  ECU_FAULT,   "Negative vehicle speed"},
         {85,   301, ECU_FAULT,   "Speed above valid range"},
         {200,  350, ECU_FAULT,   "Both inputs outside valid range"},
         {100,  301, ECU_FAULT,   "Invalid speed with high temperature"}    };

    int total = sizeof(tests) / sizeof(tests[0]);
    int passed = 0;

    for (int i = 0; i < total; i++) {
        ecu_state_t actual =
            check_vehicle(tests[i].temperature, tests[i].speed);

        if (actual == tests[i].expected) {
            printf("PASS: %s\n", tests[i].name);
            passed++;
        } else {
            printf("FAIL: %s (expected %d, got %d)\n",
                   tests[i].name, tests[i].expected, actual);
        }
    }

    printf("\nResults: %d/%d tests passed\n", passed, total);

    return (passed == total) ? 0 : 1;
}

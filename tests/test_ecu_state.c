
#include <stdio.h>
#include "ecu_state.h"

#define CHECK(condition, name) \
    do { \
        if (condition) { \
            printf("PASS: %s\n", name); \
            passed++; \
        } else { \
            printf("FAIL: %s\n", name); \
            failed++; \
        } \
    } while (0)

int main(void)
{
    int passed = 0;
    int failed = 0;

    ecu_state_init();

    CHECK(ecu_state_get() == ECU_STATE_INIT,
          "Initial state");

    CHECK(ecu_state_update(85, 60) == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL,
          "Normal input");

    CHECK(ecu_state_update(105, 60) == DIAG_TEMP_HIGH &&
          ecu_state_get() == ECU_STATE_WARNING,
          "Temperature warning");

    CHECK(ecu_state_update(85, 130) == DIAG_SPEED_HIGH &&
          ecu_state_get() == ECU_STATE_WARNING,
          "Speed warning");

    CHECK(ecu_state_update(200, 60) == DIAG_TEMP_INVALID &&
          ecu_state_get() == ECU_STATE_FAULT,
          "Invalid temperature fault");

    CHECK(ecu_state_update(85, -1) == DIAG_SPEED_INVALID &&
          ecu_state_get() == ECU_STATE_FAULT,
          "Invalid speed fault");

    CHECK(ecu_state_update(85, 60) == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL,
          "Recovery to normal");
    ecu_state_set_fault();

    CHECK(ecu_state_get() == ECU_STATE_FAULT,
          "Explicit fault-state transition");

    printf("\nState-machine results: %d passed, %d failed\n",
           passed, failed);

    return failed == 0 ? 0 : 1;
}

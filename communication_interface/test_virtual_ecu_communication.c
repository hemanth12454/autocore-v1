#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "can_bus.h"
#include "can_ids.h"

static unsigned int tests_passed = 0U;
static unsigned int tests_failed = 0U;

static void check_result(bool condition, const char *description)
{
    if (condition)
    {
        printf("[PASS] %s\n", description);
        tests_passed++;
    }
    else
    {
        printf("[FAIL] %s\n", description);
        tests_failed++;
    }
}

int main(void)
{
    can_message_t engine_message = {
        .identifier = CAN_ID_ENGINE_TEMPERATURE,
        .data = {0x64U, 0x00U},
        .dlc = 2U,
        .extended_id = false
    };

    can_message_t dashboard_message = {0};

    can_bus_init();

    /* Test 1: Engine ECU transmits */
    check_result(can_bus_transmit(&engine_message),
                 "Engine ECU transmits temperature message");

    /* Test 2: Message enters the shared bus */
    check_result(can_bus_get_message_count() == 1U,
                 "Temperature message reaches the CAN bus");

    /* Test 3: Dashboard ECU receives */
    check_result(can_bus_receive(&dashboard_message),
                 "Dashboard ECU receives CAN message");

    /* Test 4: Verify message identifier */
    check_result(
        dashboard_message.identifier == CAN_ID_ENGINE_TEMPERATURE,
        "Dashboard identifies engine temperature message");

    /* Test 5: Verify received temperature */
    uint16_t temperature =
        (uint16_t)dashboard_message.data[0] |
        ((uint16_t)dashboard_message.data[1] << 8U);

    check_result(temperature == 100U,
                 "Dashboard reconstructs temperature as 100 C");

    /* Test 6: Verify DLC */
    check_result(dashboard_message.dlc == 2U,
                 "Dashboard validates received payload length");

    /* Test 7: Verify bus is empty */
    check_result(can_bus_get_message_count() == 0U,
                 "CAN bus is empty after message reception");

    printf("\n-----------------------------\n");
    printf("VIRTUAL ECU COMMUNICATION RESULTS\n");
    printf("-----------------------------\n");
    printf("Tests Passed : %u\n", tests_passed);
    printf("Tests Failed : %u\n", tests_failed);

    if (tests_failed == 0U)
    {
        printf("RESULT: ALL TESTS PASSED\n");
        return 0;
    }

    printf("RESULT: TEST FAILURES DETECTED\n");
    return 1;
}

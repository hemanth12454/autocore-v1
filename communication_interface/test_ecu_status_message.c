
#include "ecu_status_message.h"
#include "test_uart_backend.h"
#include "uart_driver.h"

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#define CAPTURE_BUFFER_SIZE 128U

static int tests_passed = 0;
static int tests_failed = 0;

static void check_result(bool condition, const char *description)
{
    if (condition) {
        printf("[PASS] %s\n", description);
        tests_passed++;
    } else {
        printf("[FAIL] %s\n", description);
        tests_failed++;
    }
}

int main(void)
{
    uart_init();

    ecu_status_message_t message = {
    .temperature_c = 85,
    .speed_kmh = 90,
    .temperature_available = true,
    .speed_available = true,
    .state = "NORMAL",
    .diagnostic = "OK"
};

    const char expected_message[] =
        "AUTOCORE\n"
        "TEMP: 85 C\n"
        "SPEED: 90 KMH\n"
        "STATE: NORMAL\n"
        "DIAG: OK\n";

    char captured_message[CAPTURE_BUFFER_SIZE];
    uint8_t received_byte;
    uint32_t captured_length = 0U;

    /* Test 1: Transmit the ECU status message. */
    check_result(
        ecu_status_message_transmit(&message),
        "Normal ECU status message transmitted"
    );

    /* Test 2: Verify the complete message length. */
    check_result(
        test_uart_backend_get_length() ==
        strlen(expected_message),
        "Complete message length is correct"
    );

    /* Read every captured byte. */
    while (test_uart_backend_read(&received_byte)) {
        if (captured_length < CAPTURE_BUFFER_SIZE - 1U) {
            captured_message[captured_length] =
                (char)received_byte;
            captured_length++;
        }
    }

    captured_message[captured_length] = '\0';

    /* Test 3: Compare the entire transmitted message. */
    check_result(
        strcmp(captured_message, expected_message) == 0,
        "Complete ECU status message matches expected output"
    );
    /* Test 4: Verify WARNING status transmission. */
    test_uart_backend_reset();

    message.temperature_c = 105;
    message.speed_kmh = 90;
    message.state = "WARNING";
    message.diagnostic = "TEMP_HIGH";

    const char warning_message[] =
        "AUTOCORE\n"
        "TEMP: 105 C\n"
        "SPEED: 90 KMH\n"
        "STATE: WARNING\n"
        "DIAG: TEMP_HIGH\n";

    captured_length = 0U;

    bool warning_transmitted =
        ecu_status_message_transmit(&message);

    while (test_uart_backend_read(&received_byte)) {
        captured_message[captured_length++] =
            (char)received_byte;
    }

    captured_message[captured_length] = '\0';

    check_result(
        warning_transmitted &&
        strcmp(captured_message, warning_message) == 0,
        "High temperature WARNING message transmitted correctly"
    );

    /* Test 5: Verify FAULT status transmission. */
    test_uart_backend_reset();

    message.temperature_c = 25;
    message.speed_kmh = 0;
    message.state = "FAULT";
    message.diagnostic = "TEMP_SENSOR_FAILURE";

    const char fault_message[] =
        "AUTOCORE\n"
        "TEMP: 25 C\n"
        "SPEED: 0 KMH\n"
        "STATE: FAULT\n"
        "DIAG: TEMP_SENSOR_FAILURE\n";

    captured_length = 0U;

    bool fault_transmitted =
        ecu_status_message_transmit(&message);

    while (test_uart_backend_read(&received_byte)) {
        captured_message[captured_length++] =
            (char)received_byte;
    }

    captured_message[captured_length] = '\0';

    check_result(
        fault_transmitted &&
        strcmp(captured_message, fault_message) == 0,
        "Temperature sensor FAULT message transmitted correctly"
    );
    /* Test 6: Reject NULL message. */
    check_result(
        !ecu_status_message_transmit(NULL),
        "NULL message rejected"
    );

    /* Test 7: Reject NULL state. */
    message.state = NULL;

    check_result(
        !ecu_status_message_transmit(&message),
        "NULL ECU state rejected"
    );

    message.state = "NORMAL";

    /* Test 8: Reject NULL diagnostic. */
    message.diagnostic = NULL;

    check_result(
        !ecu_status_message_transmit(&message),
        "NULL diagnostic rejected"
    );


    /* Test 9: Temperature sensor unavailable. */
    test_uart_backend_reset();

    message.temperature_available = false;
    message.speed_available = true;
    message.speed_kmh = 90;
    message.state = "FAULT";
    message.diagnostic = "Temperature sensor unavailable";

    const char temp_failure_message[] =
        "AUTOCORE\n"
        "TEMP: UNAVAILABLE\n"
        "SPEED: 90 KMH\n"
        "STATE: FAULT\n"
        "DIAG: Temperature sensor unavailable\n";

    captured_length = 0U;

    bool temp_failure_transmitted =
        ecu_status_message_transmit(&message);

    while (test_uart_backend_read(&received_byte)) {
        captured_message[captured_length++] =
            (char)received_byte;
    }

    captured_message[captured_length] = '\0';

    check_result(
        temp_failure_transmitted &&
        strcmp(captured_message, temp_failure_message) == 0,
        "Unavailable temperature is reported correctly"
    );

    /* Test 10: Speed sensor unavailable. */
    test_uart_backend_reset();

    message.temperature_available = true;
    message.temperature_c = 85;
    message.speed_available = false;
    message.state = "FAULT";
    message.diagnostic = "Vehicle speed sensor unavailable";

    const char speed_failure_message[] =
        "AUTOCORE\n"
        "TEMP: 85 C\n"
        "SPEED: UNAVAILABLE\n"
        "STATE: FAULT\n"
        "DIAG: Vehicle speed sensor unavailable\n";

    captured_length = 0U;

    bool speed_failure_transmitted =
        ecu_status_message_transmit(&message);

    while (test_uart_backend_read(&received_byte)) {
        captured_message[captured_length++] =
            (char)received_byte;
    }

    captured_message[captured_length] = '\0';

    check_result(
        speed_failure_transmitted &&
        strcmp(captured_message, speed_failure_message) == 0,
        "Unavailable speed is reported correctly"
    );
    return tests_failed;
printf("\n-----------------------------\n");
printf("ECU STATUS MESSAGE TESTS\n");
printf("-----------------------------\n");
printf("Tests Passed : %d\n", tests_passed);
printf("Tests Failed : %d\n", tests_failed);

if (tests_failed == 0) {
    printf("RESULT: ALL TESTS PASSED\n");
} else {
    printf("RESULT: TESTS FAILED\n");
}
}

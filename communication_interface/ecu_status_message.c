#include "ecu_status_message.h"
#include "uart_driver.h"

#include <stdio.h>
#include <stddef.h>

bool ecu_status_message_transmit(
    const ecu_status_message_t *message
)
{
    char buffer[ECU_STATUS_MESSAGE_MAX_SIZE];
    char temperature_text[24];
    char speed_text[24];

    if (message == NULL ||
        message->state == NULL ||
        message->diagnostic == NULL) {
        return false;
    }

    if (message->temperature_available) {
        (void)snprintf(
            temperature_text,
            sizeof(temperature_text),
            "%ld C",
            (long)message->temperature_c
        );
    } else {
        (void)snprintf(
            temperature_text,
            sizeof(temperature_text),
            "UNAVAILABLE"
        );
    }

    if (message->speed_available) {
        (void)snprintf(
            speed_text,
            sizeof(speed_text),
            "%ld KMH",
            (long)message->speed_kmh
        );
    } else {
        (void)snprintf(
            speed_text,
            sizeof(speed_text),
            "UNAVAILABLE"
        );
    }

    int length = snprintf(
        buffer,
        sizeof(buffer),
        "AUTOCORE\n"
        "TEMP: %s\n"
        "SPEED: %s\n"
        "STATE: %s\n"
        "DIAG: %s\n",
        temperature_text,
        speed_text,
        message->state,
        message->diagnostic
    );

    if (length < 0 ||
        (size_t)length >= sizeof(buffer)) {
        return false;
    }

    for (int i = 0; i < length; i++) {
        if (!uart_transmit_byte((uint8_t)buffer[i])) {
            return false;
        }
    }

    return true;
}

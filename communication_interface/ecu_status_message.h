#ifndef ECU_STATUS_MESSAGE_H
#define ECU_STATUS_MESSAGE_H

#include <stdbool.h>
#include <stdint.h>

#define ECU_STATUS_MESSAGE_MAX_SIZE 128U

typedef struct {
    int32_t temperature_c;
    int32_t speed_kmh;
    bool temperature_available;
    bool speed_available;
    const char *state;
    const char *diagnostic;
} ecu_status_message_t;
bool ecu_status_message_transmit(
    const ecu_status_message_t *message
);

#endif

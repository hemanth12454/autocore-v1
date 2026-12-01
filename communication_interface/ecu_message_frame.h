#ifndef ECU_MESSAGE_FRAME_H
#define ECU_MESSAGE_FRAME_H

#include <stdbool.h>
#include <stdint.h>

#define ECU_FRAME_MAX_SIZE 128U

#define ECU_FRAME_START "<START>"
#define ECU_FRAME_END   "<END>"

typedef struct {
    int32_t temperature_c;
    int32_t speed_kmh;
    uint8_t diagnostic_code;
    char state[12];
} ecu_message_frame_t;

bool ecu_message_frame_encode(
    const ecu_message_frame_t *frame,
    char *output,
    uint32_t output_size
);

bool ecu_message_frame_decode(
    const char *input,
    ecu_message_frame_t *frame
);

#endif

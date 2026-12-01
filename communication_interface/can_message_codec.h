#ifndef CAN_MESSAGE_CODEC_H
#define CAN_MESSAGE_CODEC_H

#include <stdbool.h>
#include <stdint.h>
#include "can_message.h"

#define CAN_ENCODED_MESSAGE_MAX_SIZE 14U

bool can_message_encode(
    const can_message_t *message,
    uint8_t *output,
    uint32_t output_size,
    uint32_t *bytes_written
);
bool can_message_decode(
    const uint8_t *input,
    uint32_t input_size,
    can_message_t *message
);

#endif

#ifndef CAN_MESSAGE_H
#define CAN_MESSAGE_H

#include <stdint.h>
#include <stdbool.h>

#define CAN_STANDARD_ID_MAX  0x7FFU
#define CAN_EXTENDED_ID_MAX  0x1FFFFFFFU
#define CAN_CLASSIC_MAX_DATA 8U

typedef struct
{
    uint32_t identifier;
    uint8_t data[CAN_CLASSIC_MAX_DATA];
    uint8_t dlc;
    bool extended_id;

} can_message_t;

bool can_message_is_valid(const can_message_t *message);

#endif

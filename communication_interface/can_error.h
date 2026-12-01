#ifndef CAN_ERROR_H
#define CAN_ERROR_H

#include <stdint.h>

typedef enum
{
    CAN_ERROR_NONE = 0,
    CAN_ERROR_INVALID_MESSAGE,
    CAN_ERROR_TX_FAILURE,
    CAN_ERROR_RX_FAILURE,
    CAN_ERROR_QUEUE_OVERFLOW,
    CAN_ERROR_COUNT
} can_error_t;

void can_error_init(void);

void can_error_record(can_error_t error);

uint32_t can_error_get_count(can_error_t error);

can_error_t can_error_get_last(void);

void can_error_clear(void);

#endif


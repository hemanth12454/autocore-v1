#ifndef CAN_BUS_H
#define CAN_BUS_H

#include <stdbool.h>
#include <stdint.h>
#include "can_message.h"

#define CAN_BUS_QUEUE_CAPACITY 16U

void can_bus_init(void);

bool can_bus_transmit(const can_message_t *message);

bool can_bus_receive(can_message_t *message);

uint32_t can_bus_get_message_count(void);

uint32_t can_bus_get_drop_count(void);

#endif

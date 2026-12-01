
#include "can_bus.h"
#include "can_error.h"

#include <stddef.h>
#include <stdint.h>

static can_message_t message_queue[CAN_BUS_QUEUE_CAPACITY];

static uint32_t queue_head;
static uint32_t queue_tail;
static uint32_t queue_count;
static uint32_t dropped_messages;

void can_bus_init(void)
{
    queue_head = 0U;
    queue_tail = 0U;
    queue_count = 0U;
    dropped_messages = 0U;

    can_error_init();
}

bool can_bus_transmit(const can_message_t *message)
{
    if (!can_message_is_valid(message))
    {
        can_error_record(CAN_ERROR_INVALID_MESSAGE);
        return false;
    }

    if (queue_count >= CAN_BUS_QUEUE_CAPACITY)
    {
        if (dropped_messages < UINT32_MAX)
        {
            dropped_messages++;
        }

        can_error_record(CAN_ERROR_QUEUE_OVERFLOW);
        can_error_record(CAN_ERROR_TX_FAILURE);

        return false;
    }

    message_queue[queue_head] = *message;

    queue_head = (queue_head + 1U) % CAN_BUS_QUEUE_CAPACITY;
    queue_count++;

    return true;
}

bool can_bus_receive(can_message_t *message)
{
    if (message == NULL)
    {
        can_error_record(CAN_ERROR_RX_FAILURE);
        return false;
    }

    if (queue_count == 0U)
    {
        can_error_record(CAN_ERROR_RX_FAILURE);
        return false;
    }

    *message = message_queue[queue_tail];

    queue_tail = (queue_tail + 1U) % CAN_BUS_QUEUE_CAPACITY;
    queue_count--;

    return true;
}

uint32_t can_bus_get_message_count(void)
{
    return queue_count;
}

uint32_t can_bus_get_drop_count(void)
{
    return dropped_messages;
}


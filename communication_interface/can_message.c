#include "can_message.h"

bool can_message_is_valid(const can_message_t *message)
{
    if (message == 0)
    {
        return false;
    }

    if (message->dlc > CAN_CLASSIC_MAX_DATA)
    {
        return false;
    }

    if (message->extended_id)
    {
        if (message->identifier > CAN_EXTENDED_ID_MAX)
        {
            return false;
        }
    }
    else
    {
        if (message->identifier > CAN_STANDARD_ID_MAX)
        {
            return false;
        }
    }

    return true;
}

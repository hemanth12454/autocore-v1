#include "can_message_codec.h"
#include <stddef.h>

bool can_message_encode(
    const can_message_t *message,
    uint8_t *output,
    uint32_t output_size,
    uint32_t *bytes_written)
{
    if (message == NULL || output == NULL || bytes_written == NULL)
    {
        return false;
    }

    *bytes_written = 0U;

    if (!can_message_is_valid(message))
    {
        return false;
    }

    uint32_t required_size = message->extended_id ? 6U : 4U;

    if (required_size + message->dlc > output_size)
    {
        return false;
    }

    output[0] = message->extended_id ? 1U : 0U;

    output[1] = (uint8_t)(message->identifier & 0xFFU);
    output[2] = (uint8_t)((message->identifier >> 8U) & 0xFFU);

    if (message->extended_id)
    {
        output[3] = (uint8_t)((message->identifier >> 16U) & 0xFFU);
        output[4] = (uint8_t)((message->identifier >> 24U) & 0xFFU);
    }

    output[message->extended_id ? 5U : 3U] = message->dlc;

    uint32_t data_start = message->extended_id ? 6U : 4U;

    for (uint32_t i = 0U; i < message->dlc; i++)
    {
        output[data_start + i] = message->data[i];
    }

    *bytes_written = required_size + message->dlc;

    return true;
}
bool can_message_decode(
    const uint8_t *input,
    uint32_t input_size,
    can_message_t *message)
{
    if (input == NULL || message == NULL)
    {
        return false;
    }

    if (input_size < 4U)
    {
        return false;
    }

    if (input[0] > 1U)
    {
        return false;
    }

    bool extended_id = (input[0] == 1U);

    uint32_t header_size = extended_id ? 6U : 4U;

    if (input_size < header_size)
    {
        return false;
    }

    uint32_t identifier =
        (uint32_t)input[1] |
        ((uint32_t)input[2] << 8U);

    uint8_t dlc;

    if (extended_id)
    {
        identifier |=
            ((uint32_t)input[3] << 16U) |
            ((uint32_t)input[4] << 24U);

        dlc = input[5];
    }
    else
    {
        dlc = input[3];
    }

    if (dlc > CAN_CLASSIC_MAX_DATA)
    {
        return false;
    }

    if (input_size != header_size + dlc)
    {
        return false;
    }

    can_message_t decoded = {0};

    decoded.identifier = identifier;
    decoded.dlc = dlc;
    decoded.extended_id = extended_id;

    for (uint32_t i = 0U; i < dlc; i++)
    {
        decoded.data[i] = input[header_size + i];
    }

    if (!can_message_is_valid(&decoded))
    {
        return false;
    }

    *message = decoded;

    return true;
}


#include "diagnostic_request.h"

#include <stddef.h>

#include "can_message.h"

diagnostic_parse_result_t diagnostic_request_parse(
    const can_message_t *message,
    diagnostic_request_t *request)
{
    if (message == NULL || request == NULL)
    {
        return DIAG_PARSE_INVALID_CAN_MESSAGE;
    }

    if (!can_message_is_valid(message))
    {
        return DIAG_PARSE_INVALID_CAN_MESSAGE;
    }

    if (message->extended_id ||
        message->identifier != DIAG_CAN_REQUEST_ID)
    {
        return DIAG_PARSE_INVALID_CAN_ID;
    }

    if (message->dlc == 0U)
    {
        return DIAG_PARSE_EMPTY_REQUEST;
    }

    diagnostic_request_t parsed = {0};

    switch (message->data[0])
    {
        case DIAG_SERVICE_READ_DATA_BY_ID:
            if (message->dlc != 3U)
            {
                return DIAG_PARSE_INVALID_LENGTH;
            }

            parsed.service_id = DIAG_SERVICE_READ_DATA_BY_ID;
            parsed.data_identifier =
                ((uint16_t)message->data[1] << 8U) |
                (uint16_t)message->data[2];

            if (parsed.data_identifier != DIAG_DID_ENGINE_TEMPERATURE &&
                parsed.data_identifier != DIAG_DID_VEHICLE_SPEED &&
                parsed.data_identifier != DIAG_DID_ECU_STATE &&
                parsed.data_identifier != DIAG_DID_ECU_IDENTIFICATION)
            {
                return DIAG_PARSE_REQUEST_OUT_OF_RANGE;
            }
            break;

        case DIAG_SERVICE_READ_DTC:
            if (message->dlc != 3U)
            {
                return DIAG_PARSE_INVALID_LENGTH;
            }

            if (message->data[1] != 0x02U)
            {
                return DIAG_PARSE_UNSUPPORTED_SUBFUNCTION;
            }

            /* Only status bit 0 (testFailed) is supported. */
            if ((message->data[2] & 0xFEU) != 0U)
            {
                return DIAG_PARSE_INVALID_PARAMETER;
            }

            parsed.service_id = DIAG_SERVICE_READ_DTC;
            parsed.sub_function = message->data[1];
            parsed.status_mask = message->data[2];
            break;

        case DIAG_SERVICE_CLEAR_DTC:
            if (message->dlc != 4U)
            {
                return DIAG_PARSE_INVALID_LENGTH;
            }

            if (message->data[1] != 0xFFU ||
                message->data[2] != 0xFFU ||
                message->data[3] != 0xFFU)
            {
                return DIAG_PARSE_INVALID_PARAMETER;
            }

            parsed.service_id = DIAG_SERVICE_CLEAR_DTC;
            break;

        default:
            return DIAG_PARSE_UNSUPPORTED_SERVICE;
    }

    parsed.request_length = message->dlc;
    *request = parsed;

    return DIAG_PARSE_OK;
}


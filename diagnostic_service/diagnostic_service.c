#include <stddef.h>

#include "diagnostic_service.h"
#include "diagnostic_request.h"
#include "diagnostic_dtc.h"
#include "diagnostic_data.h"
#include "../fault_manager.h"

/*
 * Clear all active diagnostic trouble codes.
 * Historical records and occurrence counts are preserved.
 */
/*
 * Build a standard diagnostic negative response.
 *
 * Byte 0: 0x7F
 * Byte 1: Original request SID
 * Byte 2: Negative Response Code
 */
bool diagnostic_service_build_negative_response(
    uint8_t request_sid,
    diagnostic_negative_response_code_t nrc,
    can_message_t *response
)
{
    if (response == NULL)
    {
        return false;
    }

    can_message_t result = {0};

    result.identifier = DIAG_CAN_RESPONSE_ID;
    result.extended_id = false;
    result.dlc = 3U;

    result.data[0] = 0x7FU;
    result.data[1] = request_sid;
    result.data[2] = (uint8_t)nrc;

    if (!can_message_is_valid(&result))
    {
        return false;
    }

    *response = result;

    return true;
}
/*
 * Convert diagnostic parser errors into negative response codes.
 */
static bool diagnostic_service_get_nrc(
    diagnostic_parse_result_t parse_result,
    diagnostic_negative_response_code_t *nrc
)
{
    if (nrc == NULL)
    {
        return false;
    }

    switch (parse_result)
    {
        case DIAG_PARSE_UNSUPPORTED_SERVICE:
            *nrc = DIAG_NRC_SERVICE_NOT_SUPPORTED;
            return true;

        case DIAG_PARSE_UNSUPPORTED_SUBFUNCTION:
            *nrc = DIAG_NRC_SUBFUNCTION_NOT_SUPPORTED;
            return true;

        case DIAG_PARSE_INVALID_LENGTH:
            *nrc = DIAG_NRC_INCORRECT_MESSAGE_LENGTH;
            return true;

        case DIAG_PARSE_INVALID_PARAMETER:
        case DIAG_PARSE_REQUEST_OUT_OF_RANGE:
            *nrc = DIAG_NRC_REQUEST_OUT_OF_RANGE;
            return true;

        default:
            return false;
    }
}
static diagnostic_service_result_t process_clear_dtc(
    can_message_t *response
)
{
    fault_record_t record;

    for (uint32_t code = DIAG_TEMP_HIGH;
         code <= DIAG_WATCHDOG_TIMEOUT;
         code++)
    {
        if (!fault_manager_get((diagnostic_code_t)code, &record))
        {
            return DIAG_SERVICE_RESULT_ENCODING_ERROR;
        }

        if (record.active)
        {
            if (!fault_manager_clear((diagnostic_code_t)code))
            {
                return DIAG_SERVICE_RESULT_ENCODING_ERROR;
            }
        }
    }

    can_message_t result = {0};

    result.identifier = DIAG_CAN_RESPONSE_ID;
    result.extended_id = false;
    result.dlc = 1U;
    result.data[0] = 0x54U;

    if (!can_message_is_valid(&result))
    {
        return DIAG_SERVICE_RESULT_ENCODING_ERROR;
    }

    *response = result;

    return DIAG_SERVICE_RESULT_OK;
}


/*
 * Process a complete diagnostic payload independently of CAN framing.
 *
 * Read DTC positive response:
 *   59 02 01 [DTC_H DTC_M DTC_L STATUS]...
 *
 * Only status bit 0 (testFailed / active) is supported.
 */
diagnostic_service_result_t diagnostic_service_process_payload(
    const uint8_t *request_payload,
    uint16_t request_length,
    uint8_t *response_payload,
    uint16_t response_capacity,
    uint16_t *response_length
)
{
    if (request_payload == NULL ||
        response_payload == NULL ||
        response_length == NULL)
    {
        return DIAG_SERVICE_RESULT_INVALID_ARGUMENT;
    }

    *response_length = 0U;

    if (request_length > CAN_CLASSIC_MAX_DATA)
    {
        uint8_t negative[3] =
        {
            0x7FU,
            request_payload[0],
            (uint8_t)DIAG_NRC_INCORRECT_MESSAGE_LENGTH
        };

        *response_length = 3U;

        if (response_capacity < 3U)
        {
            return DIAG_SERVICE_RESULT_BUFFER_TOO_SMALL;
        }

        for (uint16_t i = 0U; i < 3U; i++)
        {
            response_payload[i] = negative[i];
        }

        return DIAG_SERVICE_RESULT_PARSE_ERROR;
    }

    can_message_t request = {0};
    request.identifier = DIAG_CAN_REQUEST_ID;
    request.extended_id = false;
    request.dlc = (uint8_t)request_length;

    for (uint16_t i = 0U; i < request_length; i++)
    {
        request.data[i] = request_payload[i];
    }

    diagnostic_request_t parsed_request = {0};

    diagnostic_parse_result_t parse_result =
        diagnostic_request_parse(&request, &parsed_request);

    uint8_t result_payload[31] = {0};
    uint16_t result_length = 0U;

    if (parse_result != DIAG_PARSE_OK)
    {
        diagnostic_negative_response_code_t nrc;

        if (!diagnostic_service_get_nrc(parse_result, &nrc))
        {
            return DIAG_SERVICE_RESULT_PARSE_ERROR;
        }

        result_payload[0] = 0x7FU;
        result_payload[1] = request_payload[0];
        result_payload[2] = (uint8_t)nrc;
        result_length = 3U;

        diagnostic_service_result_t service_result =
            DIAG_SERVICE_RESULT_PARSE_ERROR;

        if (response_capacity < result_length)
        {
            *response_length = result_length;
            return DIAG_SERVICE_RESULT_BUFFER_TOO_SMALL;
        }

        for (uint16_t i = 0U; i < result_length; i++)
        {
            response_payload[i] = result_payload[i];
        }

        *response_length = result_length;
        return service_result;
    }

    if (parsed_request.service_id == DIAG_SERVICE_READ_DATA_BY_ID)
    {
        can_message_t can_response = {0};

        diagnostic_data_result_t data_result =
            diagnostic_data_read(
                parsed_request.data_identifier,
                &can_response);

        if (data_result == DIAG_DATA_OK)
        {
            result_length = can_response.dlc;

            for (uint16_t i = 0U; i < result_length; i++)
            {
                result_payload[i] = can_response.data[i];
            }
        }
        else
        {
            diagnostic_negative_response_code_t nrc;

            if (data_result == DIAG_DATA_UNSUPPORTED_DID)
            {
                nrc = DIAG_NRC_REQUEST_OUT_OF_RANGE;
            }
            else if (data_result == DIAG_DATA_SENSOR_UNAVAILABLE ||
                     data_result == DIAG_DATA_INVALID_ECU_STATE)
            {
                nrc = DIAG_NRC_CONDITIONS_NOT_CORRECT;
            }
            else
            {
                return DIAG_SERVICE_RESULT_ENCODING_ERROR;
            }

            result_payload[0] = 0x7FU;
            result_payload[1] = DIAG_SERVICE_READ_DATA_BY_ID;
            result_payload[2] = (uint8_t)nrc;
            result_length = 3U;
        }
    }
    else if (parsed_request.service_id == DIAG_SERVICE_CLEAR_DTC)
    {
        can_message_t can_response = {0};

        diagnostic_service_result_t clear_result =
            process_clear_dtc(&can_response);

        if (clear_result != DIAG_SERVICE_RESULT_OK)
        {
            return clear_result;
        }

        result_length = can_response.dlc;

        for (uint16_t i = 0U; i < result_length; i++)
        {
            result_payload[i] = can_response.data[i];
        }
    }
    else if (parsed_request.service_id == DIAG_SERVICE_READ_DTC)
    {
        diagnostic_dtc_record_t records[7] = {{0}};
        uint32_t record_count = 0U;

        diagnostic_dtc_result_t dtc_result =
            diagnostic_dtc_read_matching(
                parsed_request.status_mask,
                records,
                7U,
                &record_count);

        if (dtc_result == DIAG_DTC_UNSUPPORTED_STATUS_MASK)
        {
            result_payload[0] = 0x7FU;
            result_payload[1] = DIAG_SERVICE_READ_DTC;
            result_payload[2] = (uint8_t)DIAG_NRC_REQUEST_OUT_OF_RANGE;
            result_length = 3U;
        }
        else if (dtc_result != DIAG_DTC_OK)
        {
            return DIAG_SERVICE_RESULT_ENCODING_ERROR;
        }
        else
        {
            result_payload[0] = 0x59U;
            result_payload[1] = 0x02U;
            result_payload[2] = 0x01U;

            result_length = 3U;

            for (uint32_t i = 0U; i < record_count; i++)
            {
                uint32_t code = records[i].dtc_code;

                result_payload[result_length++] =
                    (uint8_t)(code >> 16U);

                result_payload[result_length++] =
                    (uint8_t)(code >> 8U);

                result_payload[result_length++] =
                    (uint8_t)code;

                result_payload[result_length++] =
                    records[i].active ? 0x01U : 0x00U;
            }
        }
    }
    else
    {
        return DIAG_SERVICE_RESULT_PARSE_ERROR;
    }

    *response_length = result_length;

    if (response_capacity < result_length)
    {
        return DIAG_SERVICE_RESULT_BUFFER_TOO_SMALL;
    }

    for (uint16_t i = 0U; i < result_length; i++)
    {
        response_payload[i] = result_payload[i];
    }

    return DIAG_SERVICE_RESULT_OK;
}

diagnostic_service_result_t diagnostic_service_process(
    const can_message_t *request,
    can_message_t *response
)
{
    if (request == NULL || response == NULL)
    {
        return DIAG_SERVICE_RESULT_INVALID_ARGUMENT;
    }

    diagnostic_request_t parsed_request = {0};

    diagnostic_parse_result_t parse_result =
        diagnostic_request_parse(request, &parsed_request);

    if (parse_result != DIAG_PARSE_OK)
{
    diagnostic_negative_response_code_t nrc;

    if (diagnostic_service_get_nrc(parse_result, &nrc))
    {
        if (diagnostic_service_build_negative_response(
                request->data[0],
                nrc,
                response))
        {
            return DIAG_SERVICE_RESULT_PARSE_ERROR;
        }

        return DIAG_SERVICE_RESULT_ENCODING_ERROR;
    }

    return DIAG_SERVICE_RESULT_PARSE_ERROR;
}    /*
     * Service 0x22: Read Data By Identifier
     */
    if (parsed_request.service_id == DIAG_SERVICE_READ_DATA_BY_ID)
    {
        diagnostic_data_result_t data_result =
            diagnostic_data_read(
                parsed_request.data_identifier,
                response);

        if (data_result == DIAG_DATA_OK)
        {
            return DIAG_SERVICE_RESULT_OK;
        }

        if (data_result == DIAG_DATA_UNSUPPORTED_DID)
        {
            if (diagnostic_service_build_negative_response(
                    DIAG_SERVICE_READ_DATA_BY_ID,
                    DIAG_NRC_REQUEST_OUT_OF_RANGE,
                    response))
            {
                return DIAG_SERVICE_RESULT_PARSE_ERROR;
            }

            return DIAG_SERVICE_RESULT_ENCODING_ERROR;
        }

        if (data_result == DIAG_DATA_SENSOR_UNAVAILABLE ||
            data_result == DIAG_DATA_INVALID_ECU_STATE)
        {
            if (diagnostic_service_build_negative_response(
                    DIAG_SERVICE_READ_DATA_BY_ID,
                    DIAG_NRC_CONDITIONS_NOT_CORRECT,
                    response))
            {
                return DIAG_SERVICE_RESULT_PARSE_ERROR;
            }

            return DIAG_SERVICE_RESULT_ENCODING_ERROR;
        }

        return DIAG_SERVICE_RESULT_ENCODING_ERROR;
    }

    /* Service 0x14: Clear Diagnostic Information */
    if (parsed_request.service_id == DIAG_SERVICE_CLEAR_DTC)
    {
        return process_clear_dtc(response);
    }

    /* Service 0x19: Read DTC Information */
    if (parsed_request.service_id != DIAG_SERVICE_READ_DTC)
    {
        return DIAG_SERVICE_RESULT_PARSE_ERROR;
    }

    diagnostic_dtc_record_t dtc_record = {0};
    uint32_t active_count = 0U;

    diagnostic_dtc_result_t dtc_result =
        diagnostic_dtc_read_active(&dtc_record, &active_count);

    if (dtc_result == DIAG_DTC_NO_ACTIVE_FAULT)
    {
        can_message_t negative_response = {0};

        negative_response.identifier = DIAG_CAN_RESPONSE_ID;
        negative_response.extended_id = false;
        negative_response.dlc = 3U;

        negative_response.data[0] = 0x7FU;
        negative_response.data[1] = DIAG_SERVICE_READ_DTC;
        negative_response.data[2] =
            DIAG_NRC_CONDITIONS_NOT_CORRECT;

        *response = negative_response;

        return DIAG_SERVICE_RESULT_NO_ACTIVE_DTC;
    }

    if (dtc_result != DIAG_DTC_OK)
    {
        return DIAG_SERVICE_RESULT_ENCODING_ERROR;
    }

    if (!diagnostic_dtc_encode_response(&dtc_record, response))
    {
        return DIAG_SERVICE_RESULT_ENCODING_ERROR;
    }

    return DIAG_SERVICE_RESULT_OK;
}

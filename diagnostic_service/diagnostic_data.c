#include "diagnostic_data.h"

#include <stddef.h>

#include "../ecu_state.h"
#include "../sensor_acquisition.h"

/* Project-defined ECU identification: ASCII "AC01". */
#define DIAG_ECU_IDENTIFICATION_0  0x41U
#define DIAG_ECU_IDENTIFICATION_1  0x43U
#define DIAG_ECU_IDENTIFICATION_2  0x30U
#define DIAG_ECU_IDENTIFICATION_3  0x31U

#define DIAG_POSITIVE_RESPONSE_OFFSET  0x40U
#define DIAG_RESPONSE_HEADER_LENGTH   3U
#define DIAG_INT32_DATA_LENGTH        4U

/*
 * Encode a signed 32-bit value as four big-endian bytes.
 * Conversion to uint32_t preserves the two's-complement
 * bit representation modulo 2^32.
 */
static void encode_int32_big_endian(
    int32_t value,
    uint8_t *destination)
{
    uint32_t encoded = (uint32_t)value;

    destination[0] = (uint8_t)(encoded >> 24U);
    destination[1] = (uint8_t)(encoded >> 16U);
    destination[2] = (uint8_t)(encoded >> 8U);
    destination[3] = (uint8_t)encoded;
}

diagnostic_data_result_t diagnostic_data_read(
    uint16_t data_identifier,
    can_message_t *response)
{
    can_message_t result = {0};
    vehicle_sensor_data_t sensor_data = {0};

    if (response == NULL)
    {
        return DIAG_DATA_INVALID_ARGUMENT;
    }

    /*
     * Validate the DID before accessing sensors.
     */
    switch (data_identifier)
    {
        case DIAG_DID_ENGINE_TEMPERATURE:
        case DIAG_DID_VEHICLE_SPEED:
        case DIAG_DID_ECU_STATE:
        case DIAG_DID_ECU_IDENTIFICATION:
            break;

        default:
            return DIAG_DATA_UNSUPPORTED_DID;
    }

    /*
     * Construct the CAN response header.
     */
    result.identifier = DIAG_CAN_RESPONSE_ID;
    result.extended_id = false;
    result.data[0] =
        (uint8_t)(DIAG_SERVICE_READ_DATA_BY_ID +
                  DIAG_POSITIVE_RESPONSE_OFFSET);

    result.data[1] = (uint8_t)(data_identifier >> 8U);
    result.data[2] = (uint8_t)data_identifier;

    switch (data_identifier)
    {
        case DIAG_DID_ENGINE_TEMPERATURE:
        {
            (void)sensor_acquisition_read(&sensor_data);

            if (!sensor_data.temperature.available)
            {
                return DIAG_DATA_SENSOR_UNAVAILABLE;
            }

            encode_int32_big_endian(
                sensor_data.temperature.value,
                &result.data[DIAG_RESPONSE_HEADER_LENGTH]);

            result.dlc =
                DIAG_RESPONSE_HEADER_LENGTH +
                DIAG_INT32_DATA_LENGTH;
            break;
        }

        case DIAG_DID_VEHICLE_SPEED:
        {
            (void)sensor_acquisition_read(&sensor_data);

            if (!sensor_data.speed.available)
            {
                return DIAG_DATA_SENSOR_UNAVAILABLE;
            }

            encode_int32_big_endian(
                sensor_data.speed.value,
                &result.data[DIAG_RESPONSE_HEADER_LENGTH]);

            result.dlc =
                DIAG_RESPONSE_HEADER_LENGTH +
                DIAG_INT32_DATA_LENGTH;
            break;
        }

        case DIAG_DID_ECU_STATE:
        {
            ecu_state_t state = ecu_state_get();

            if (state > ECU_STATE_FAULT)
{
    return DIAG_DATA_INVALID_ECU_STATE;
}

            result.data[3] = (uint8_t)state;
            result.dlc = 4U;
            break;
        }

        case DIAG_DID_ECU_IDENTIFICATION:
        {
            result.data[3] = DIAG_ECU_IDENTIFICATION_0;
            result.data[4] = DIAG_ECU_IDENTIFICATION_1;
            result.data[5] = DIAG_ECU_IDENTIFICATION_2;
            result.data[6] = DIAG_ECU_IDENTIFICATION_3;
            result.dlc = 7U;
            break;
        }

        default:
            return DIAG_DATA_UNSUPPORTED_DID;
    }

    /*
     * Publish the completed response only after success.
     */
    *response = result;

    return DIAG_DATA_OK;
}

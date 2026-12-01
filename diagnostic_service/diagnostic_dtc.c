#include <stddef.h>

#include "diagnostic_dtc.h"
#include "diagnostic_protocol.h"
#include "../fault_manager.h"
static const diagnostic_dtc_mapping_t dtc_mapping[] =
{
    { DIAG_TEMP_HIGH, DTC_TEMP_HIGH },
    { DIAG_SPEED_HIGH, DTC_SPEED_HIGH },
    { DIAG_TEMP_INVALID, DTC_TEMP_INVALID },
    { DIAG_SPEED_INVALID, DTC_SPEED_INVALID },
    { DIAG_TEMP_SENSOR_FAILURE, DTC_TEMP_SENSOR_FAILURE },
    { DIAG_SPEED_SENSOR_FAILURE, DTC_SPEED_SENSOR_FAILURE },
    { DIAG_WATCHDOG_TIMEOUT, DTC_WATCHDOG_TIMEOUT }
};

#define DTC_MAPPING_COUNT \
    (sizeof(dtc_mapping) / sizeof(dtc_mapping[0]))

bool diagnostic_dtc_get_code(
    diagnostic_code_t diagnostic_code,
    uint32_t *out_dtc
)
{
    if (out_dtc == NULL)
    {
        return false;
    }

    for (size_t i = 0U; i < DTC_MAPPING_COUNT; i++)
    {
        if (dtc_mapping[i].diagnostic_code == diagnostic_code)
        {
            *out_dtc = dtc_mapping[i].dtc_code;
            return true;
        }
    }

    return false;
}
diagnostic_dtc_result_t diagnostic_dtc_read_active(
    diagnostic_dtc_record_t *out_record,
    uint32_t *out_active_count
)
{
    if (out_record == NULL || out_active_count == NULL)
    {
        return DIAG_DTC_INVALID_ARGUMENT;
    }

    diagnostic_dtc_record_t result = {0};
    uint32_t active_count = 0U;

    for (diagnostic_code_t code = DIAG_TEMP_HIGH;
         code <= DIAG_WATCHDOG_TIMEOUT;
         code++)
    {
        fault_record_t fault;

        if (!fault_manager_get(code, &fault))
        {
            return DIAG_DTC_INVALID_ARGUMENT;
        }

        if (fault.active)
        {
            uint32_t dtc_code = 0U;

            if (!diagnostic_dtc_get_code(code, &dtc_code))
            {
                return DIAG_DTC_INVALID_ARGUMENT;
            }

            active_count++;

            if (active_count == 1U)
            {
                result.dtc_code = dtc_code;
                result.diagnostic_code = code;
                result.occurrence_count = fault.occurrence_count;
                result.severity = (uint8_t)fault.severity;
                result.active = true;
            }
        }
    }

    *out_active_count = active_count;

    if (active_count == 0U)
    {
        return DIAG_DTC_NO_ACTIVE_FAULT;
    }

    *out_record = result;

    return DIAG_DTC_OK;
}
diagnostic_dtc_result_t diagnostic_dtc_read_matching(
    uint8_t status_mask,
    diagnostic_dtc_record_t *out_records,
    uint32_t capacity,
    uint32_t *out_count
)
{
    if (out_count == NULL)
    {
        return DIAG_DTC_INVALID_ARGUMENT;
    }

    *out_count = 0U;

    if ((status_mask & 0xFEU) != 0U)
    {
        return DIAG_DTC_UNSUPPORTED_STATUS_MASK;
    }

    if (capacity > 0U && out_records == NULL)
    {
        return DIAG_DTC_INVALID_ARGUMENT;
    }

    uint32_t matching_count = 0U;

    /* First pass: count matching records without modifying the buffer. */
    for (size_t i = 0U; i < DTC_MAPPING_COUNT; i++)
    {
        fault_record_t fault;

        if (!fault_manager_get(dtc_mapping[i].diagnostic_code, &fault))
        {
            return DIAG_DTC_INVALID_ARGUMENT;
        }

        uint8_t record_status = fault.active ? 0x01U : 0x00U;

        if ((record_status & status_mask) != 0U)
        {
            matching_count++;
        }
    }

    *out_count = matching_count;

    if (matching_count > capacity)
    {
        return DIAG_DTC_BUFFER_TOO_SMALL;
    }

    /* Second pass: populate the caller-provided buffer. */
    uint32_t output_index = 0U;

    for (size_t i = 0U; i < DTC_MAPPING_COUNT; i++)
    {
        fault_record_t fault;

        if (!fault_manager_get(dtc_mapping[i].diagnostic_code, &fault))
        {
            *out_count = 0U;
            return DIAG_DTC_INVALID_ARGUMENT;
        }

        uint8_t record_status = fault.active ? 0x01U : 0x00U;

        if ((record_status & status_mask) != 0U)
        {
            diagnostic_dtc_record_t record = {0};

            record.dtc_code = dtc_mapping[i].dtc_code;
            record.diagnostic_code = dtc_mapping[i].diagnostic_code;
            record.occurrence_count = fault.occurrence_count;
            record.severity = (uint8_t)fault.severity;
            record.active = fault.active;

            out_records[output_index] = record;
            output_index++;
        }
    }

    return DIAG_DTC_OK;
}

bool diagnostic_dtc_encode_response(
    const diagnostic_dtc_record_t *record,
    can_message_t *response
)
{
    if (record == NULL || response == NULL)
    {
        return false;
    }

    if (!record->active || record->dtc_code > 0xFFFFFFUL)
    {
        return false;
    }

    can_message_t result = {0};

    result.identifier = DIAG_CAN_RESPONSE_ID;
    result.extended_id = false;
    result.dlc = 6U;

    result.data[0] = 0x59U;
    result.data[1] = 0x02U;

    result.data[2] = (uint8_t)(record->dtc_code >> 16U);
    result.data[3] = (uint8_t)(record->dtc_code >> 8U);
    result.data[4] = (uint8_t)record->dtc_code;

    result.data[5] = 0x01U;

    if (!can_message_is_valid(&result))
    {
        return false;
    }

    *response = result;

    return true;
}


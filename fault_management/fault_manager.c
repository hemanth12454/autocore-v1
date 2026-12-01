
#include <stddef.h>
#include "fault_manager.h"
#include "fault_event_logger.h"

#define FAULT_CODE_COUNT 8U

static fault_record_t fault_records[FAULT_CODE_COUNT];

static bool valid_fault_code(diagnostic_code_t code)
{
    return code >= DIAG_TEMP_HIGH &&
           code <= DIAG_WATCHDOG_TIMEOUT;
}
static fault_severity_t get_severity(diagnostic_code_t code)
{
    switch (code) {
        case DIAG_TEMP_HIGH:
        case DIAG_SPEED_HIGH:
            return FAULT_SEVERITY_WARNING;

        case DIAG_TEMP_INVALID:
        case DIAG_SPEED_INVALID:
        case DIAG_TEMP_SENSOR_FAILURE:
        case DIAG_SPEED_SENSOR_FAILURE:
        case DIAG_WATCHDOG_TIMEOUT:
            return FAULT_SEVERITY_CRITICAL;

        case DIAG_OK:
        default:
            return FAULT_SEVERITY_NONE;
    }
}
void fault_manager_init(void)
{
    for (uint32_t i = 0U; i < FAULT_CODE_COUNT; i++) {
        fault_records[i].code = (diagnostic_code_t)i;
        fault_records[i].severity =
            get_severity((diagnostic_code_t)i);
        fault_records[i].occurrence_count = 0U;
        fault_records[i].active = false;
    }

    fault_event_logger_init();
}

bool fault_manager_report(diagnostic_code_t code)
{
    if (!valid_fault_code(code) || code == DIAG_OK) {
        return false;
    }

    fault_record_t *record = &fault_records[(uint32_t)code];

    fault_event_type_t event_type =
        record->active
            ? FAULT_EVENT_REPEATED
            : FAULT_EVENT_ACTIVATED;

    if (record->occurrence_count < UINT32_MAX) {
        record->occurrence_count++;
    }

    record->active = true;

    fault_event_logger_record(event_type, code);

    return true;
}

bool fault_manager_clear(diagnostic_code_t code)
{
    if (!valid_fault_code(code) || code == DIAG_OK) {
        return false;
    }

    fault_record_t *record = &fault_records[(uint32_t)code];

    if (record->active) {
        record->active = false;

        fault_event_logger_record(
            FAULT_EVENT_CLEARED,
            code
        );
    }

    return true;
}

bool fault_manager_get(diagnostic_code_t code,
                       fault_record_t *out_record)
{
    if (!valid_fault_code(code) || out_record == NULL) {
        return false;
    }

    *out_record = fault_records[(uint32_t)code];
    return true;
}


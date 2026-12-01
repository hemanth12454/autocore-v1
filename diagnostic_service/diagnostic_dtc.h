#ifndef DIAGNOSTIC_DTC_H
#define DIAGNOSTIC_DTC_H

#include <stdbool.h>
#include <stdint.h>

#include "../ecu_diagnostics.h"
#include "../communication_interface/can_message.h"
/*
 * Project-defined 24-bit Diagnostic Trouble Codes.
 * These are not official manufacturer-assigned DTCs.
 */

#define DTC_TEMP_HIGH             0xA10101UL
#define DTC_SPEED_HIGH            0xA10201UL
#define DTC_TEMP_INVALID          0xA10301UL
#define DTC_SPEED_INVALID         0xA10401UL
#define DTC_TEMP_SENSOR_FAILURE   0xA10501UL
#define DTC_SPEED_SENSOR_FAILURE  0xA10601UL
#define DTC_WATCHDOG_TIMEOUT      0xA10701UL

typedef struct
{
    diagnostic_code_t diagnostic_code;
    uint32_t dtc_code;
} diagnostic_dtc_mapping_t;

/*
 * Convert an internal diagnostic code into its project DTC.
 */
bool diagnostic_dtc_get_code(
    diagnostic_code_t diagnostic_code,
    uint32_t *out_dtc
);
typedef struct
{
    uint32_t dtc_code;
    diagnostic_code_t diagnostic_code;
    uint32_t occurrence_count;
    uint8_t severity;
    bool active;
} diagnostic_dtc_record_t;

typedef enum
{
    DIAG_DTC_OK = 0,
    DIAG_DTC_INVALID_ARGUMENT,
    DIAG_DTC_NO_ACTIVE_FAULT,
    DIAG_DTC_BUFFER_TOO_SMALL,
    DIAG_DTC_UNSUPPORTED_STATUS_MASK
} diagnostic_dtc_result_t;


/*
 * Retrieve all DTC records matching the requested status mask.
 * Supported status bit: 0x01 (testFailed / active).
 * A zero mask matches no records.
 */
diagnostic_dtc_result_t diagnostic_dtc_read_matching(
    uint8_t status_mask,
    diagnostic_dtc_record_t *out_records,
    uint32_t capacity,
    uint32_t *out_count
);

diagnostic_dtc_result_t diagnostic_dtc_read_active(
    diagnostic_dtc_record_t *out_record,
    uint32_t *out_active_count
);
bool diagnostic_dtc_encode_response(
    const diagnostic_dtc_record_t *record,
    can_message_t *response
);
#endif

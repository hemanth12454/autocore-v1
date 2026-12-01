#ifndef DIAGNOSTIC_PROTOCOL_H
#define DIAGNOSTIC_PROTOCOL_H

#include <stdint.h>
#include "can_message.h"

/* Diagnostic CAN identifiers */
#define DIAG_CAN_REQUEST_ID   0x600U
#define DIAG_CAN_RESPONSE_ID  0x608U

/* Diagnostic service identifiers */
typedef enum
{
    DIAG_SERVICE_CLEAR_DTC          = 0x14,
    DIAG_SERVICE_READ_DTC           = 0x19,
    DIAG_SERVICE_READ_DATA_BY_ID    = 0x22

} diagnostic_service_id_t;

/* Project-defined Data Identifiers */
typedef enum
{
    DIAG_DID_ENGINE_TEMPERATURE = 0x0101,
    DIAG_DID_VEHICLE_SPEED      = 0x0102,
    DIAG_DID_ECU_STATE          = 0x0103,
    DIAG_DID_ECU_IDENTIFICATION = 0xF190

} diagnostic_data_id_t;

/* Diagnostic Negative Response Codes */
typedef enum
{
    DIAG_NRC_SERVICE_NOT_SUPPORTED       = 0x11,
    DIAG_NRC_SUBFUNCTION_NOT_SUPPORTED   = 0x12,
    DIAG_NRC_INCORRECT_MESSAGE_LENGTH    = 0x13,
    DIAG_NRC_CONDITIONS_NOT_CORRECT      = 0x22,
    DIAG_NRC_REQUEST_OUT_OF_RANGE        = 0x31

} diagnostic_negative_response_code_t;

/* Diagnostic protocol limits */
#define DIAG_PROTOCOL_MAX_DATA CAN_CLASSIC_MAX_DATA

#endif

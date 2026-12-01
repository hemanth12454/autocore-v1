#ifndef DIAGNOSTIC_REQUEST_H
#define DIAGNOSTIC_REQUEST_H

#include <stdbool.h>
#include <stdint.h>

#include "diagnostic_protocol.h"

/* Diagnostic parser result */
typedef enum
{
    DIAG_PARSE_OK = 0,
    DIAG_PARSE_INVALID_CAN_MESSAGE,
    DIAG_PARSE_INVALID_CAN_ID,
    DIAG_PARSE_EMPTY_REQUEST,
    DIAG_PARSE_UNSUPPORTED_SERVICE,
    DIAG_PARSE_INVALID_LENGTH,
    DIAG_PARSE_INVALID_PARAMETER,
    DIAG_PARSE_UNSUPPORTED_SUBFUNCTION,
    DIAG_PARSE_REQUEST_OUT_OF_RANGE

} diagnostic_parse_result_t;

/* Parsed diagnostic request */
typedef struct
{
    diagnostic_service_id_t service_id;
    uint16_t data_identifier;
    uint8_t sub_function;
    uint8_t status_mask;
    uint8_t request_length;

} diagnostic_request_t;

/* Validate and decode a diagnostic CAN request */
diagnostic_parse_result_t diagnostic_request_parse(
    const can_message_t *message,
    diagnostic_request_t *request
);

#endif

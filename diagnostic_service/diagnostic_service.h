#ifndef DIAGNOSTIC_SERVICE_H
#define DIAGNOSTIC_SERVICE_H

#include <stdbool.h>
#include <stdint.h>

#include "diagnostic_protocol.h"

typedef enum
{
    DIAG_SERVICE_RESULT_OK = 0,
    DIAG_SERVICE_RESULT_INVALID_ARGUMENT,
    DIAG_SERVICE_RESULT_PARSE_ERROR,
    DIAG_SERVICE_RESULT_NO_ACTIVE_DTC,
    DIAG_SERVICE_RESULT_ENCODING_ERROR,
    DIAG_SERVICE_RESULT_BUFFER_TOO_SMALL
} diagnostic_service_result_t;


/*
 * Process a complete diagnostic payload independently of CAN framing.
 * response_length receives the required/produced payload length.
 */
diagnostic_service_result_t diagnostic_service_process_payload(
    const uint8_t *request_payload,
    uint16_t request_length,
    uint8_t *response_payload,
    uint16_t response_capacity,
    uint16_t *response_length
);

diagnostic_service_result_t diagnostic_service_process(
    const can_message_t *request,
    can_message_t *response
);
/*
 * Build a three-byte diagnostic negative response.
 */
bool diagnostic_service_build_negative_response(
    uint8_t request_sid,
    diagnostic_negative_response_code_t nrc,
    can_message_t *response
);
#endif

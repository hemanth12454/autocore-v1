#ifndef DIAGNOSTIC_DATA_H
#define DIAGNOSTIC_DATA_H

#include <stdint.h>

#include "diagnostic_protocol.h"

/* Result of a Read Data By Identifier operation. */
typedef enum
{
    DIAG_DATA_OK = 0,
    DIAG_DATA_INVALID_ARGUMENT,
    DIAG_DATA_UNSUPPORTED_DID,
    DIAG_DATA_SENSOR_UNAVAILABLE,
    DIAG_DATA_INVALID_ECU_STATE

} diagnostic_data_result_t;

/* Read a project-defined DID and construct a positive CAN response. */
diagnostic_data_result_t diagnostic_data_read(
    uint16_t data_identifier,
    can_message_t *response
);

#endif

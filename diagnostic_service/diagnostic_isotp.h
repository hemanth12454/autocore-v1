#ifndef DIAGNOSTIC_ISOTP_H
#define DIAGNOSTIC_ISOTP_H

#include <stdbool.h>
#include <stdint.h>

#include "../communication_interface/isotp_transport.h"
#include "diagnostic_service.h"

typedef enum
{
    DIAG_ISOTP_RESULT_OK = 0,
    DIAG_ISOTP_RESULT_IN_PROGRESS,
    DIAG_ISOTP_RESULT_INVALID_ARGUMENT,
    DIAG_ISOTP_RESULT_INVALID_CAN_ID,
    DIAG_ISOTP_RESULT_TRANSPORT_ERROR,
    DIAG_ISOTP_RESULT_SERVICE_ERROR,
    DIAG_ISOTP_RESULT_TX_BUSY
} diagnostic_isotp_result_t;

typedef struct
{
    isotp_rx_context_t rx;
    isotp_tx_context_t tx;
} diagnostic_isotp_context_t;

void diagnostic_isotp_init(
    diagnostic_isotp_context_t *context
);

diagnostic_isotp_result_t diagnostic_isotp_process_request_frame(
    diagnostic_isotp_context_t *context,
    const can_message_t *incoming_frame,
    uint32_t now_us,
    can_message_t *flow_control_response,
    bool *flow_control_ready,
    can_message_t *response_first_frame,
    bool *response_frame_ready
);

diagnostic_isotp_result_t diagnostic_isotp_process_flow_control(
    diagnostic_isotp_context_t *context,
    const can_message_t *incoming_flow_control,
    uint32_t now_us
);

diagnostic_isotp_result_t diagnostic_isotp_get_next_response_frame(
    diagnostic_isotp_context_t *context,
    uint32_t now_us,
    can_message_t *response_frame
);

void diagnostic_isotp_check_timeouts(
    diagnostic_isotp_context_t *context,
    uint32_t now_us
);

#endif

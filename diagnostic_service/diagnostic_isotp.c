#include <string.h>

#include "diagnostic_isotp.h"
#include "diagnostic_protocol.h"

static diagnostic_isotp_result_t diagnostic_isotp_build_single_frame(
    const uint8_t *payload,
    uint16_t payload_length,
    can_message_t *frame
)
{
    if (payload == NULL || frame == NULL ||
        payload_length == 0U || payload_length > 7U)
    {
        return DIAG_ISOTP_RESULT_INVALID_ARGUMENT;
    }

    memset(frame, 0, sizeof(*frame));

    frame->identifier = DIAG_CAN_RESPONSE_ID;
    frame->extended_id = false;
    frame->dlc = (uint8_t)(payload_length + 1U);
    frame->data[0] = (uint8_t)payload_length;

    memcpy(&frame->data[1], payload, payload_length);

    if (!can_message_is_valid(frame))
    {
        return DIAG_ISOTP_RESULT_TRANSPORT_ERROR;
    }

    return DIAG_ISOTP_RESULT_OK;
}

void diagnostic_isotp_init(
    diagnostic_isotp_context_t *context
)
{
    if (context == NULL)
    {
        return;
    }

    isotp_rx_init(&context->rx);
    isotp_tx_init(&context->tx);
}

diagnostic_isotp_result_t diagnostic_isotp_process_request_frame(
    diagnostic_isotp_context_t *context,
    const can_message_t *incoming_frame,
    uint32_t now_us,
    can_message_t *flow_control_response,
    bool *flow_control_ready,
    can_message_t *response_first_frame,
    bool *response_frame_ready
)
{
    if (context == NULL ||
        incoming_frame == NULL ||
        flow_control_response == NULL ||
        flow_control_ready == NULL ||
        response_first_frame == NULL ||
        response_frame_ready == NULL)
    {
        return DIAG_ISOTP_RESULT_INVALID_ARGUMENT;
    }

    *flow_control_ready = false;
    *response_frame_ready = false;

    if (!can_message_is_valid(incoming_frame) ||
        incoming_frame->extended_id ||
        incoming_frame->identifier != DIAG_CAN_REQUEST_ID)
    {
        return DIAG_ISOTP_RESULT_INVALID_CAN_ID;
    }

    if (context->tx.state != ISOTP_TX_IDLE)
    {
        return DIAG_ISOTP_RESULT_TX_BUSY;
    }

    uint8_t request_payload[ISOTP_MAX_PAYLOAD_LENGTH] = {0};
    uint16_t request_length = 0U;

    isotp_result_t rx_result = isotp_rx_process(
        &context->rx,
        incoming_frame,
        DIAG_CAN_RESPONSE_ID,
        now_us,
        flow_control_response,
        flow_control_ready,
        request_payload,
        sizeof(request_payload),
        &request_length
    );

    if (rx_result == ISOTP_RESULT_IN_PROGRESS)
    {
        return DIAG_ISOTP_RESULT_IN_PROGRESS;
    }

    if (rx_result != ISOTP_RESULT_OK)
    {
        return DIAG_ISOTP_RESULT_TRANSPORT_ERROR;
    }

    uint8_t response_payload[ISOTP_MAX_PAYLOAD_LENGTH] = {0};
    uint16_t response_length = 0U;

    diagnostic_service_result_t service_result =
        diagnostic_service_process_payload(
            request_payload,
            request_length,
            response_payload,
            sizeof(response_payload),
            &response_length
        );

    /*
     * PARSE_ERROR is allowed here because the diagnostic service
     * has already constructed a negative response payload.
     */
    if (service_result != DIAG_SERVICE_RESULT_OK &&
        service_result != DIAG_SERVICE_RESULT_PARSE_ERROR)
    {
        return DIAG_ISOTP_RESULT_SERVICE_ERROR;
    }

    if (response_length == 0U ||
        response_length > ISOTP_MAX_PAYLOAD_LENGTH)
    {
        return DIAG_ISOTP_RESULT_SERVICE_ERROR;
    }

    if (response_length <= 7U)
    {
        diagnostic_isotp_result_t frame_result =
            diagnostic_isotp_build_single_frame(
                response_payload,
                response_length,
                response_first_frame
            );

        if (frame_result != DIAG_ISOTP_RESULT_OK)
        {
            return frame_result;
        }

        *response_frame_ready = true;
        return DIAG_ISOTP_RESULT_OK;
    }

    isotp_result_t tx_result = isotp_tx_start(
        &context->tx,
        DIAG_CAN_RESPONSE_ID,
        response_payload,
        response_length,
        now_us,
        response_first_frame
    );

    if (tx_result == ISOTP_RESULT_BUSY)
    {
        return DIAG_ISOTP_RESULT_TX_BUSY;
    }

    if (tx_result != ISOTP_RESULT_IN_PROGRESS)
    {
        return DIAG_ISOTP_RESULT_TRANSPORT_ERROR;
    }

    *response_frame_ready = true;
    return DIAG_ISOTP_RESULT_IN_PROGRESS;
}

diagnostic_isotp_result_t diagnostic_isotp_process_flow_control(
    diagnostic_isotp_context_t *context,
    const can_message_t *incoming_flow_control,
    uint32_t now_us
)
{
    if (context == NULL || incoming_flow_control == NULL)
    {
        return DIAG_ISOTP_RESULT_INVALID_ARGUMENT;
    }

    if (!can_message_is_valid(incoming_flow_control) ||
        incoming_flow_control->extended_id ||
        incoming_flow_control->identifier != DIAG_CAN_REQUEST_ID)
    {
        return DIAG_ISOTP_RESULT_INVALID_CAN_ID;
    }

    isotp_result_t result = isotp_tx_process_flow_control(
        &context->tx,
        incoming_flow_control,
        now_us
    );

    if (result == ISOTP_RESULT_IN_PROGRESS)
    {
        return DIAG_ISOTP_RESULT_IN_PROGRESS;
    }

    return DIAG_ISOTP_RESULT_TRANSPORT_ERROR;
}

diagnostic_isotp_result_t diagnostic_isotp_get_next_response_frame(
    diagnostic_isotp_context_t *context,
    uint32_t now_us,
    can_message_t *response_frame
)
{
    if (context == NULL || response_frame == NULL)
    {
        return DIAG_ISOTP_RESULT_INVALID_ARGUMENT;
    }

    isotp_result_t result = isotp_tx_next_frame(
        &context->tx,
        DIAG_CAN_RESPONSE_ID,
        now_us,
        response_frame
    );

    if (result == ISOTP_RESULT_OK)
    {
        return DIAG_ISOTP_RESULT_OK;
    }

    if (result == ISOTP_RESULT_IN_PROGRESS)
    {
        return DIAG_ISOTP_RESULT_IN_PROGRESS;
    }

    return DIAG_ISOTP_RESULT_TRANSPORT_ERROR;
}

void diagnostic_isotp_check_timeouts(
    diagnostic_isotp_context_t *context,
    uint32_t now_us
)
{
    if (context == NULL)
    {
        return;
    }

    isotp_rx_check_timeout(&context->rx, now_us);
    isotp_tx_check_timeout(&context->tx, now_us);
}

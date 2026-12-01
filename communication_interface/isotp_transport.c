#include <stddef.h>
#include <string.h>

#include "isotp_transport.h"

void isotp_rx_init(isotp_rx_context_t *context)
{
    if (context == NULL)
    {
        return;
    }

    memset(context, 0, sizeof(*context));
    context->state = ISOTP_RX_IDLE;
}

isotp_result_t isotp_rx_configure_flow_control(
    isotp_rx_context_t *context,
    uint8_t block_size
)
{
    if (context == NULL)
    {
        return ISOTP_RESULT_INVALID_ARGUMENT;
    }

    if (context->state != ISOTP_RX_IDLE)
    {
        return ISOTP_RESULT_BUSY;
    }

    context->configured_block_size = block_size;
    context->block_size = block_size;
    context->block_counter = 0U;

    return ISOTP_RESULT_OK;
}

static void isotp_rx_reset_transfer(isotp_rx_context_t *context)
{
    uint8_t configured_block_size = context->configured_block_size;

    memset(context, 0, sizeof(*context));
    context->state = ISOTP_RX_IDLE;
    context->configured_block_size = configured_block_size;
    context->block_size = configured_block_size;
}

void isotp_tx_init(isotp_tx_context_t *context)
{
    if (context == NULL)
    {
        return;
    }

    memset(context, 0, sizeof(*context));
    context->state = ISOTP_TX_IDLE;
}

void isotp_rx_check_timeout(
    isotp_rx_context_t *context,
    uint32_t now_us
)
{
    if (context == NULL || context->state != ISOTP_RX_RECEIVING)
    {
        return;
    }

    if ((uint32_t)(now_us - context->last_activity_us) >
        ISOTP_TIMEOUT_US)
    {
        isotp_rx_reset_transfer(context);
    }
}

void isotp_tx_check_timeout(
    isotp_tx_context_t *context,
    uint32_t now_us
)
{
    if (context == NULL || context->state == ISOTP_TX_IDLE)
    {
        return;
    }

    if ((uint32_t)(now_us - context->last_activity_us) >
        ISOTP_TIMEOUT_US)
    {
        isotp_tx_init(context);
    }
}

static bool isotp_valid_stmin(uint8_t stmin)
{
    return (stmin <= 0x7FU) ||
           (stmin >= 0xF1U && stmin <= 0xF9U);
}

static bool isotp_valid_standard_identifier(uint32_t identifier)
{
    return identifier <= CAN_STANDARD_ID_MAX;
}

static void isotp_build_flow_control(
    uint32_t identifier,
    uint8_t flow_status,
    uint8_t block_size,
    uint8_t stmin,
    can_message_t *response
)
{
    memset(response, 0, sizeof(*response));

    response->identifier = identifier;
    response->extended_id = false;
    response->dlc = CAN_CLASSIC_MAX_DATA;

    response->data[0] =
        (uint8_t)(ISOTP_PCI_FLOW_CONTROL | flow_status);

    response->data[1] = block_size;
    response->data[2] = stmin;
}

isotp_result_t isotp_rx_process(
    isotp_rx_context_t *context,
    const can_message_t *frame,
    uint32_t flow_control_identifier,
    uint32_t now_us,
    can_message_t *flow_control_response,
    bool *flow_control_ready,
    uint8_t *payload,
    uint16_t payload_capacity,
    uint16_t *payload_length
)
{
    if (context == NULL ||
        frame == NULL ||
        flow_control_ready == NULL ||
        payload_length == NULL)
    {
        return ISOTP_RESULT_INVALID_ARGUMENT;
    }

    *flow_control_ready = false;
    *payload_length = 0U;

    if (!can_message_is_valid(frame) ||
        frame->extended_id ||
        frame->dlc == 0U ||
        !isotp_valid_standard_identifier(flow_control_identifier))
    {
        return ISOTP_RESULT_INVALID_FRAME;
    }

    isotp_rx_check_timeout(context, now_us);

    uint8_t pci_type =
        (uint8_t)(frame->data[0] & 0xF0U);

    if (pci_type == ISOTP_PCI_SINGLE_FRAME)
    {
        uint8_t length =
            (uint8_t)(frame->data[0] & 0x0FU);

        if (context->state != ISOTP_RX_IDLE)
        {
            isotp_rx_reset_transfer(context);
        }

        if (length == 0U ||
            length > 7U ||
            length > (uint8_t)(frame->dlc - 1U))
        {
            return ISOTP_RESULT_INVALID_FRAME;
        }

        if (payload == NULL || payload_capacity < length)
        {
            *payload_length = length;
            return ISOTP_RESULT_OVERFLOW;
        }

        memcpy(payload, &frame->data[1], length);
        *payload_length = length;

        return ISOTP_RESULT_OK;
    }

    if (pci_type == ISOTP_PCI_FIRST_FRAME)
    {
        if (frame->dlc != CAN_CLASSIC_MAX_DATA ||
            context->state != ISOTP_RX_IDLE ||
            flow_control_response == NULL)
        {
            return ISOTP_RESULT_INVALID_FRAME;
        }

        uint16_t total_length =
            (uint16_t)(((uint16_t)(frame->data[0] & 0x0FU) << 8U) |
                       frame->data[1]);

        if (total_length <= 7U)
        {
            return ISOTP_RESULT_INVALID_FRAME;
        }

        if (total_length > ISOTP_MAX_PAYLOAD_LENGTH)
        {
            isotp_build_flow_control(
                flow_control_identifier,
                ISOTP_FLOW_STATUS_OVERFLOW,
                0U,
                0U,
                flow_control_response
            );

            *flow_control_ready = true;
            return ISOTP_RESULT_OVERFLOW;
        }

        context->expected_length = total_length;
        context->received_length = 6U;
        context->next_sequence_number = 1U;
        context->block_size = context->configured_block_size;
        context->block_counter = 0U;
        context->wait_frame_count = 0U;
        context->last_activity_us = now_us;

        memcpy(context->buffer, &frame->data[2], 6U);

        context->state = ISOTP_RX_RECEIVING;

        isotp_build_flow_control(
            flow_control_identifier,
            ISOTP_FLOW_STATUS_CTS,
            context->block_size,
            ISOTP_DEFAULT_STMIN,
            flow_control_response
        );

        *flow_control_ready = true;

        return ISOTP_RESULT_IN_PROGRESS;
    }

    if (pci_type == ISOTP_PCI_CONSECUTIVE_FRAME)
    {
        if (context->state != ISOTP_RX_RECEIVING ||
            frame->dlc < 2U)
        {
            return ISOTP_RESULT_UNEXPECTED_FRAME;
        }

        uint8_t sequence_number =
            (uint8_t)(frame->data[0] & 0x0FU);

        if (sequence_number != context->next_sequence_number)
        {
            isotp_rx_reset_transfer(context);
            return ISOTP_RESULT_SEQUENCE_ERROR;
        }

        uint16_t remaining =
            (uint16_t)(context->expected_length -
                       context->received_length);

        uint16_t available =
            (uint16_t)(frame->dlc - 1U);

        if (available < remaining &&
            frame->dlc != CAN_CLASSIC_MAX_DATA)
        {
            return ISOTP_RESULT_INVALID_FRAME;
        }

        uint16_t copy_length =
            (available < remaining) ? available : remaining;

        memcpy(
            &context->buffer[context->received_length],
            &frame->data[1],
            copy_length
        );

        context->received_length =
            (uint16_t)(context->received_length + copy_length);

        context->next_sequence_number =
            (uint8_t)((context->next_sequence_number + 1U) & 0x0FU);

        context->last_activity_us = now_us;

        if (context->received_length == context->expected_length)
        {
            if (payload == NULL ||
                payload_capacity < context->expected_length)
            {
                *payload_length = context->expected_length;
                isotp_rx_reset_transfer(context);
                return ISOTP_RESULT_OVERFLOW;
            }

            memcpy(
                payload,
                context->buffer,
                context->expected_length
            );

            *payload_length = context->expected_length;
            isotp_rx_reset_transfer(context);

            return ISOTP_RESULT_OK;
        }

        context->block_counter++;

        if (context->block_size != 0U &&
            context->block_counter >= context->block_size)
        {
            context->block_counter = 0U;

            isotp_build_flow_control(
                flow_control_identifier,
                ISOTP_FLOW_STATUS_CTS,
                context->block_size,
                ISOTP_DEFAULT_STMIN,
                flow_control_response
            );

            *flow_control_ready = true;
        }

        return ISOTP_RESULT_IN_PROGRESS;
    }

    return ISOTP_RESULT_UNEXPECTED_FRAME;
}

isotp_result_t isotp_tx_start(
    isotp_tx_context_t *context,
    uint32_t can_identifier,
    const uint8_t *payload,
    uint16_t payload_length,
    uint32_t now_us,
    can_message_t *first_frame
)
{
    if (context == NULL ||
        payload == NULL ||
        first_frame == NULL)
    {
        return ISOTP_RESULT_INVALID_ARGUMENT;
    }

    if (!isotp_valid_standard_identifier(can_identifier))
    {
        return ISOTP_RESULT_INVALID_ARGUMENT;
    }

    if (context->state != ISOTP_TX_IDLE)
    {
        return ISOTP_RESULT_BUSY;
    }

    if (payload_length <= 7U ||
        payload_length > ISOTP_MAX_PAYLOAD_LENGTH)
    {
        return ISOTP_RESULT_INVALID_ARGUMENT;
    }

    memset(first_frame, 0, sizeof(*first_frame));

    context->total_length = payload_length;
    context->sent_length = 6U;
    context->next_sequence_number = 1U;
    context->block_size = 0U;
    context->block_counter = 0U;
    context->wait_frame_count = 0U;
    context->stmin = 0U;
    context->last_activity_us = now_us;
    context->next_send_time_us = now_us;

    memcpy(context->buffer, payload, payload_length);

    first_frame->identifier = can_identifier;
    first_frame->extended_id = false;
    first_frame->dlc = CAN_CLASSIC_MAX_DATA;

    first_frame->data[0] =
        (uint8_t)(ISOTP_PCI_FIRST_FRAME |
                  ((payload_length >> 8U) & 0x0FU));

    first_frame->data[1] = (uint8_t)payload_length;

    memcpy(&first_frame->data[2], payload, 6U);

    context->state = ISOTP_TX_WAIT_FLOW_CONTROL;

    return ISOTP_RESULT_IN_PROGRESS;
}

isotp_result_t isotp_tx_process_flow_control(
    isotp_tx_context_t *context,
    const can_message_t *flow_control,
    uint32_t now_us
)
{
    if (context == NULL || flow_control == NULL)
    {
        return ISOTP_RESULT_INVALID_ARGUMENT;
    }

    if (!can_message_is_valid(flow_control) ||
        flow_control->extended_id ||
        flow_control->dlc < 3U ||
        (flow_control->data[0] & 0xF0U) !=
            ISOTP_PCI_FLOW_CONTROL)
    {
        return ISOTP_RESULT_INVALID_FRAME;
    }

    if (context->state != ISOTP_TX_WAIT_FLOW_CONTROL)
    {
        return ISOTP_RESULT_UNEXPECTED_FRAME;
    }

    uint8_t flow_status =
        (uint8_t)(flow_control->data[0] & 0x0FU);

    if (flow_status == ISOTP_FLOW_STATUS_OVERFLOW)
    {
        isotp_tx_init(context);
        return ISOTP_RESULT_OVERFLOW;
    }

    if (flow_status == ISOTP_FLOW_STATUS_WAIT)
    {
        context->wait_frame_count++;
        context->last_activity_us = now_us;

        if (context->wait_frame_count > ISOTP_MAX_WAIT_FRAMES)
        {
            isotp_tx_init(context);
            return ISOTP_RESULT_WAIT_LIMIT;
        }

        return ISOTP_RESULT_IN_PROGRESS;
    }

    if (flow_status != ISOTP_FLOW_STATUS_CTS)
    {
        return ISOTP_RESULT_INVALID_FRAME;
    }

    uint8_t stmin = flow_control->data[2];

    if (!isotp_valid_stmin(stmin))
    {
        isotp_tx_init(context);
        return ISOTP_RESULT_UNSUPPORTED_STMIN;
    }

    context->block_size = flow_control->data[1];
    context->block_counter = 0U;
    context->stmin = stmin;
    context->wait_frame_count = 0U;
    context->last_activity_us = now_us;

    uint32_t separation_us =
        (stmin <= 0x7FU)
            ? ((uint32_t)stmin * 1000U)
            : ((uint32_t)(stmin - 0xF0U) * 100U);

    context->next_send_time_us = now_us + separation_us;
    context->state = ISOTP_TX_SENDING_CONSECUTIVE;

    return ISOTP_RESULT_IN_PROGRESS;
}

isotp_result_t isotp_tx_next_frame(
    isotp_tx_context_t *context,
    uint32_t can_identifier,
    uint32_t now_us,
    can_message_t *next_frame
)
{
    if (context == NULL || next_frame == NULL)
    {
        return ISOTP_RESULT_INVALID_ARGUMENT;
    }

    if (!isotp_valid_standard_identifier(can_identifier))
    {
        return ISOTP_RESULT_INVALID_ARGUMENT;
    }

    if (context->state != ISOTP_TX_SENDING_CONSECUTIVE)
    {
        return ISOTP_RESULT_UNEXPECTED_FRAME;
    }

    isotp_tx_check_timeout(context, now_us);

    if (context->state == ISOTP_TX_IDLE)
    {
        return ISOTP_RESULT_TIMEOUT;
    }

    if ((int32_t)(now_us - context->next_send_time_us) < 0)
    {
        return ISOTP_RESULT_IN_PROGRESS;
    }

    if (context->sent_length >= context->total_length)
    {
        isotp_tx_init(context);
        return ISOTP_RESULT_OK;
    }

    memset(next_frame, 0, sizeof(*next_frame));

    next_frame->identifier = can_identifier;
    next_frame->extended_id = false;
    next_frame->dlc = CAN_CLASSIC_MAX_DATA;

    next_frame->data[0] =
        (uint8_t)(ISOTP_PCI_CONSECUTIVE_FRAME |
                  (context->next_sequence_number & 0x0FU));

    uint16_t remaining =
        (uint16_t)(context->total_length - context->sent_length);

    uint16_t copy_length =
        (remaining < 7U) ? remaining : 7U;

    memcpy(
        &next_frame->data[1],
        &context->buffer[context->sent_length],
        copy_length
    );

    context->sent_length =
        (uint16_t)(context->sent_length + copy_length);

    context->next_sequence_number =
        (uint8_t)((context->next_sequence_number + 1U) & 0x0FU);

    context->block_counter++;
    context->last_activity_us = now_us;

    uint32_t separation_us =
        (context->stmin <= 0x7FU)
            ? ((uint32_t)context->stmin * 1000U)
            : ((uint32_t)(context->stmin - 0xF0U) * 100U);

    context->next_send_time_us = now_us + separation_us;

    if (context->sent_length >= context->total_length)
    {
        isotp_tx_init(context);
        return ISOTP_RESULT_OK;
    }

    if (context->block_size != 0U &&
        context->block_counter >= context->block_size)
    {
        context->state = ISOTP_TX_WAIT_FLOW_CONTROL;
    }

    return ISOTP_RESULT_IN_PROGRESS;
}

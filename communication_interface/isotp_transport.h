#ifndef ISOTP_TRANSPORT_H
#define ISOTP_TRANSPORT_H

#include <stdbool.h>
#include <stdint.h>

#include "can_message.h"

#define ISOTP_MAX_PAYLOAD_LENGTH       256U
#define ISOTP_MAX_WAIT_FRAMES          3U
#define ISOTP_TIMEOUT_US               1000000UL
#define ISOTP_DEFAULT_BLOCK_SIZE       0U
#define ISOTP_DEFAULT_STMIN            0U

#define ISOTP_PCI_SINGLE_FRAME          0x00U
#define ISOTP_PCI_FIRST_FRAME           0x10U
#define ISOTP_PCI_CONSECUTIVE_FRAME     0x20U
#define ISOTP_PCI_FLOW_CONTROL          0x30U

#define ISOTP_FLOW_STATUS_CTS           0x00U
#define ISOTP_FLOW_STATUS_WAIT          0x01U
#define ISOTP_FLOW_STATUS_OVERFLOW      0x02U

typedef enum
{
    ISOTP_RESULT_OK = 0,
    ISOTP_RESULT_IN_PROGRESS,
    ISOTP_RESULT_INVALID_ARGUMENT,
    ISOTP_RESULT_INVALID_FRAME,
    ISOTP_RESULT_UNEXPECTED_FRAME,
    ISOTP_RESULT_SEQUENCE_ERROR,
    ISOTP_RESULT_OVERFLOW,
    ISOTP_RESULT_TIMEOUT,
    ISOTP_RESULT_WAIT_LIMIT,
    ISOTP_RESULT_UNSUPPORTED_STMIN,
    ISOTP_RESULT_BUSY
} isotp_result_t;

typedef enum
{
    ISOTP_RX_IDLE = 0,
    ISOTP_RX_RECEIVING
} isotp_rx_state_t;

typedef enum
{
    ISOTP_TX_IDLE = 0,
    ISOTP_TX_WAIT_FLOW_CONTROL,
    ISOTP_TX_SENDING_CONSECUTIVE
} isotp_tx_state_t;

typedef struct
{
    isotp_rx_state_t state;
    uint8_t buffer[ISOTP_MAX_PAYLOAD_LENGTH];
    uint16_t expected_length;
    uint16_t received_length;
    uint8_t next_sequence_number;
    uint8_t block_size;
    uint8_t configured_block_size;
    uint8_t block_counter;
    uint8_t wait_frame_count;
    uint32_t last_activity_us;
} isotp_rx_context_t;

typedef struct
{
    isotp_tx_state_t state;
    uint8_t buffer[ISOTP_MAX_PAYLOAD_LENGTH];
    uint16_t total_length;
    uint16_t sent_length;
    uint8_t next_sequence_number;
    uint8_t block_size;
    uint8_t block_counter;
    uint8_t wait_frame_count;
    uint8_t stmin;
    uint32_t last_activity_us;
    uint32_t next_send_time_us;
} isotp_tx_context_t;

isotp_result_t isotp_rx_configure_flow_control(
    isotp_rx_context_t *context,
    uint8_t block_size
);

void isotp_rx_init(isotp_rx_context_t *context);

void isotp_tx_init(isotp_tx_context_t *context);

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
);

isotp_result_t isotp_tx_start(
    isotp_tx_context_t *context,
    uint32_t can_identifier,
    const uint8_t *payload,
    uint16_t payload_length,
    uint32_t now_us,
    can_message_t *first_frame
);

isotp_result_t isotp_tx_process_flow_control(
    isotp_tx_context_t *context,
    const can_message_t *flow_control,
    uint32_t now_us
);

isotp_result_t isotp_tx_next_frame(
    isotp_tx_context_t *context,
    uint32_t can_identifier,
    uint32_t now_us,
    can_message_t *next_frame
);

void isotp_rx_check_timeout(
    isotp_rx_context_t *context,
    uint32_t now_us
);

void isotp_tx_check_timeout(
    isotp_tx_context_t *context,
    uint32_t now_us
);

#endif

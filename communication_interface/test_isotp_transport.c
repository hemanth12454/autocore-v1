#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "isotp_transport.h"

static unsigned int tests_passed = 0U;
static unsigned int tests_failed = 0U;

#define TEST_ASSERT(condition, description)                 \
    do                                                       \
    {                                                        \
        if (condition)                                       \
        {                                                    \
            tests_passed++;                                  \
            printf("[PASS] %s\n", description);              \
        }                                                    \
        else                                                 \
        {                                                    \
            tests_failed++;                                  \
            printf("[FAIL] %s (line %d)\n",                  \
                   description, __LINE__);                   \
        }                                                    \
    } while (0)

static can_message_t make_frame(
    uint32_t identifier,
    uint8_t dlc,
    const uint8_t *data)
{
    can_message_t frame;

    memset(&frame, 0, sizeof(frame));
    frame.identifier = identifier;
    frame.dlc = dlc;
    frame.extended_id = false;

    if (data != NULL && dlc <= CAN_CLASSIC_MAX_DATA)
    {
        memcpy(frame.data, data, dlc);
    }

    return frame;
}

static can_message_t make_flow_control(
    uint8_t flow_status,
    uint8_t block_size,
    uint8_t stmin)
{
    uint8_t data[8] = {
        (uint8_t)(ISOTP_PCI_FLOW_CONTROL | flow_status),
        block_size,
        stmin,
        0U, 0U, 0U, 0U, 0U
    };

    return make_frame(0x608U, 8U, data);
}

static void print_summary(void)
{
    printf("\nISO-TP TEST SUMMARY\n");
    printf("Passed: %u\n", tests_passed);
    printf("Failed: %u\n", tests_failed);
    printf("Total:  %u\n", tests_passed + tests_failed);
}

int main(void)
{
    printf("AutoCore Issue 6 - ISO-TP Transport Tests\n\n");

    isotp_rx_context_t rx_context;
    isotp_tx_context_t tx_context;

    isotp_rx_init(&rx_context);
    isotp_tx_init(&tx_context);

    TEST_ASSERT(rx_context.state == ISOTP_RX_IDLE,
                "RX initialization sets IDLE state");

    TEST_ASSERT(tx_context.state == ISOTP_TX_IDLE,
                "TX initialization sets IDLE state");

    can_message_t sample = make_frame(0x600U, 3U, NULL);

    TEST_ASSERT(can_message_is_valid(&sample),
                "Standard CAN frame helper creates valid frame");


    uint8_t received_payload[ISOTP_MAX_PAYLOAD_LENGTH] = {0};
    uint16_t received_length = 0U;
    can_message_t flow_response;
    bool flow_ready = false;

    uint8_t sf_data[4] = {0x03U, 0x11U, 0x22U, 0x33U};
    can_message_t sf_frame = make_frame(0x600U, 4U, sf_data);

    isotp_result_t result = isotp_rx_process(
        &rx_context, &sf_frame, 0x608U, 100U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_OK,
                "Single Frame reception succeeds");
    TEST_ASSERT(received_length == 3U &&
                received_payload[0] == 0x11U &&
                received_payload[1] == 0x22U &&
                received_payload[2] == 0x33U,
                "Single Frame payload is copied correctly");

    uint8_t ff_data[8] = {
        0x10U, 0x0CU, 0x01U, 0x02U,
        0x03U, 0x04U, 0x05U, 0x06U
    };
    can_message_t ff_frame = make_frame(0x600U, 8U, ff_data);

    flow_ready = false;
    result = isotp_rx_process(
        &rx_context, &ff_frame, 0x608U, 200U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS,
                "First Frame starts multi-frame reception");
    TEST_ASSERT(rx_context.state == ISOTP_RX_RECEIVING &&
                rx_context.expected_length == 12U &&
                rx_context.received_length == 6U,
                "First Frame initializes receive context");
    TEST_ASSERT(flow_ready &&
                (flow_response.data[0] & 0x0FU) == ISOTP_FLOW_STATUS_CTS,
                "First Frame generates Flow Control CTS");


    uint8_t tx_payload[12] = {
        0x19U, 0x02U, 0x01U, 0x10U,
        0x20U, 0x30U, 0x40U, 0x50U,
        0x60U, 0x70U, 0x80U, 0x90U
    };
    can_message_t first_tx_frame;

    result = isotp_tx_start(
        &tx_context, 0x600U, tx_payload,
        sizeof(tx_payload), 300U, &first_tx_frame);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                tx_context.state == ISOTP_TX_WAIT_FLOW_CONTROL,
                "TX First Frame waits for Flow Control");

    can_message_t cts_frame = make_flow_control(
        ISOTP_FLOW_STATUS_CTS, 0U, 0U);

    result = isotp_tx_process_flow_control(
        &tx_context, &cts_frame, 400U);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                tx_context.state == ISOTP_TX_SENDING_CONSECUTIVE,
                "TX accepts Flow Control CTS");


    uint8_t cf_data[8] = {
        0x21U, 0x07U, 0x08U, 0x09U,
        0x0AU, 0x0BU, 0x0CU, 0x00U
    };
    can_message_t cf_frame = make_frame(0x600U, 8U, cf_data);

    result = isotp_rx_process(
        &rx_context, &cf_frame, 0x608U, 500U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_OK,
                "Consecutive Frame completes multi-frame reception");
    TEST_ASSERT(received_length == 12U,
                "Completed multi-frame payload has correct length");
    TEST_ASSERT(received_payload[0] == 0x01U &&
                received_payload[5] == 0x06U &&
                received_payload[6] == 0x07U &&
                received_payload[11] == 0x0CU,
                "Reassembled payload preserves byte order");

    result = isotp_rx_process(
        &rx_context, &cf_frame, 0x608U, 600U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_UNEXPECTED_FRAME,
                "Consecutive Frame without active reception is rejected");

    result = isotp_rx_process(
        &rx_context, &ff_frame, 0x608U, 700U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    uint8_t wrong_sequence_data[8] = {
        0x22U, 0x07U, 0x08U, 0x09U,
        0x0AU, 0x0BU, 0x0CU, 0x00U
    };
    can_message_t wrong_sequence_frame =
        make_frame(0x600U, 8U, wrong_sequence_data);

    result = isotp_rx_process(
        &rx_context, &wrong_sequence_frame, 0x608U, 800U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_SEQUENCE_ERROR,
                "Incorrect Consecutive Frame sequence is rejected");
    TEST_ASSERT(rx_context.state == ISOTP_RX_IDLE,
                "Sequence error resets receive context");


    result = isotp_tx_start(
        &tx_context, 0x600U, tx_payload,
        sizeof(tx_payload), 1000U, &first_tx_frame);

    cts_frame = make_flow_control(ISOTP_FLOW_STATUS_CTS, 0U, 0U);

    result = isotp_tx_process_flow_control(
        &tx_context, &cts_frame, 1000U);

    can_message_t consecutive_tx_frame;

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 1000U, &consecutive_tx_frame);

    TEST_ASSERT(result == ISOTP_RESULT_OK,
                "TX generates final Consecutive Frame and completes transmission");

    TEST_ASSERT((consecutive_tx_frame.data[0] & 0x0FU) == 1U,
                "TX Consecutive Frame starts with sequence number 1");

    TEST_ASSERT(memcmp(
                    &consecutive_tx_frame.data[1],
                    &tx_payload[6],
                    6U) == 0,
                "TX final Consecutive Frame carries correct payload bytes");

    TEST_ASSERT(tx_context.state == ISOTP_TX_IDLE,
                "TX returns to IDLE after successful completion");


    isotp_rx_init(&rx_context);

    result = isotp_rx_configure_flow_control(&rx_context, 1U);

    TEST_ASSERT(result == ISOTP_RESULT_OK &&
                rx_context.configured_block_size == 1U,
                "RX accepts configured block size of one");

    uint8_t block_ff_data[8] = {
        0x10U, 0x14U, 0x01U, 0x02U,
        0x03U, 0x04U, 0x05U, 0x06U
    };
    can_message_t block_ff =
        make_frame(0x600U, 8U, block_ff_data);

    flow_ready = false;
    result = isotp_rx_process(
        &rx_context, &block_ff, 0x608U, 2000U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                flow_ready && flow_response.data[1] == 1U,
                "Initial CTS advertises configured block size");

    uint8_t block_cf1_data[8] = {
        0x21U, 0x07U, 0x08U, 0x09U,
        0x0AU, 0x0BU, 0x0CU, 0x0DU
    };
    can_message_t block_cf1 =
        make_frame(0x600U, 8U, block_cf1_data);

    flow_ready = false;
    result = isotp_rx_process(
        &rx_context, &block_cf1, 0x608U, 2100U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                flow_ready &&
                (flow_response.data[0] & 0x0FU) ==
                    ISOTP_FLOW_STATUS_CTS,
                "Receiver sends another CTS after one CF");

    TEST_ASSERT(rx_context.block_counter == 0U,
                "Receiver resets block counter after CTS");

    uint8_t block_cf2_data[8] = {
        0x22U, 0x0EU, 0x0FU, 0x10U,
        0x11U, 0x12U, 0x13U, 0x14U
    };
    can_message_t block_cf2 =
        make_frame(0x600U, 8U, block_cf2_data);

    flow_ready = false;
    result = isotp_rx_process(
        &rx_context, &block_cf2, 0x608U, 2200U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_OK &&
                received_length == 20U,
                "Receiver completes payload after second block");

    TEST_ASSERT(rx_context.state == ISOTP_RX_IDLE &&
                rx_context.configured_block_size == 1U,
                "Configured block size persists after transfer");


    isotp_tx_init(&tx_context);

    uint8_t stmin_payload[20];
    for (uint8_t i = 0U; i < 20U; i++)
    {
        stmin_payload[i] = (uint8_t)(i + 1U);
    }

    result = isotp_tx_start(
        &tx_context, 0x600U, stmin_payload,
        sizeof(stmin_payload), 1000U, &first_tx_frame);

    cts_frame = make_flow_control(
        ISOTP_FLOW_STATUS_CTS, 0U, 5U);

    result = isotp_tx_process_flow_control(
        &tx_context, &cts_frame, 2000U);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                tx_context.stmin == 5U &&
                tx_context.next_send_time_us == 7000U,
                "TX calculates negotiated 5 ms STmin");

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 6999U, &consecutive_tx_frame);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                tx_context.sent_length == 6U,
                "TX waits before STmin deadline");

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 7000U, &consecutive_tx_frame);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                tx_context.sent_length == 13U &&
                (consecutive_tx_frame.data[0] & 0x0FU) == 1U,
                "TX sends first CF at STmin deadline");

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 11999U, &consecutive_tx_frame);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                tx_context.sent_length == 13U,
                "TX enforces STmin between consecutive frames");

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 12000U, &consecutive_tx_frame);

    TEST_ASSERT(result == ISOTP_RESULT_OK &&
                tx_context.state == ISOTP_TX_IDLE &&
                (consecutive_tx_frame.data[0] & 0x0FU) == 2U,
                "TX sends final CF at next STmin deadline");


    isotp_tx_init(&tx_context);

    uint8_t submillisecond_payload[14] = {
        0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U,
        0x08U, 0x09U, 0x0AU, 0x0BU, 0x0CU, 0x0DU, 0x0EU
    };

    result = isotp_tx_start(
        &tx_context, 0x600U, submillisecond_payload,
        sizeof(submillisecond_payload), 15000U, &first_tx_frame);

    cts_frame = make_flow_control(
        ISOTP_FLOW_STATUS_CTS, 0U, 0xF1U);

    result = isotp_tx_process_flow_control(
        &tx_context, &cts_frame, 16000U);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                tx_context.stmin == 0xF1U &&
                tx_context.next_send_time_us == 16100U,
                "TX converts STmin 0xF1 to 100 microseconds");

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 16099U, &consecutive_tx_frame);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                tx_context.sent_length == 6U,
                "TX waits until 100 microsecond STmin deadline");

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 16100U, &consecutive_tx_frame);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                tx_context.sent_length == 13U &&
                (consecutive_tx_frame.data[0] & 0x0FU) == 1U,
                "TX sends CF at 100 microsecond STmin deadline");


    isotp_tx_init(&tx_context);

    result = isotp_tx_start(
        &tx_context, 0x600U, tx_payload,
        sizeof(tx_payload), 20000U, &first_tx_frame);

    can_message_t wait_frame = make_flow_control(
        ISOTP_FLOW_STATUS_WAIT, 0U, 0U);

    for (uint8_t i = 0U; i < ISOTP_MAX_WAIT_FRAMES; i++)
    {
        result = isotp_tx_process_flow_control(
            &tx_context, &wait_frame, 20100U + i);

        TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                    tx_context.state == ISOTP_TX_WAIT_FLOW_CONTROL,
                    "TX accepts Flow Control WAIT within limit");
    }

    result = isotp_tx_process_flow_control(
        &tx_context, &wait_frame, 20200U);

    TEST_ASSERT(result == ISOTP_RESULT_WAIT_LIMIT,
                "TX rejects WAIT frame beyond configured limit");

    TEST_ASSERT(tx_context.state == ISOTP_TX_IDLE,
                "TX resets after WAIT-frame limit is exceeded");


    isotp_tx_init(&tx_context);

    result = isotp_tx_start(
        &tx_context, 0x600U, tx_payload,
        sizeof(tx_payload), 30000U, &first_tx_frame);

    can_message_t overflow_frame = make_flow_control(
        ISOTP_FLOW_STATUS_OVERFLOW, 0U, 0U);

    result = isotp_tx_process_flow_control(
        &tx_context, &overflow_frame, 30100U);

    TEST_ASSERT(result == ISOTP_RESULT_OVERFLOW,
                "TX rejects Flow Control OVERFLOW");

    TEST_ASSERT(tx_context.state == ISOTP_TX_IDLE,
                "TX resets after Flow Control OVERFLOW");


    isotp_rx_init(&rx_context);

    result = isotp_rx_process(
        &rx_context, &ff_frame, 0x608U, 40000U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                rx_context.state == ISOTP_RX_RECEIVING,
                "RX starts transfer before timeout test");

    isotp_rx_check_timeout(
        &rx_context, 40000U + ISOTP_TIMEOUT_US + 1U);

    TEST_ASSERT(rx_context.state == ISOTP_RX_IDLE,
                "RX resets after reception timeout");

    isotp_tx_init(&tx_context);

    result = isotp_tx_start(
        &tx_context, 0x600U, tx_payload,
        sizeof(tx_payload), 50000U, &first_tx_frame);

    isotp_tx_check_timeout(
        &tx_context, 50000U + ISOTP_TIMEOUT_US + 1U);

    TEST_ASSERT(tx_context.state == ISOTP_TX_IDLE,
                "TX resets after transmission timeout");


    isotp_tx_init(&tx_context);

    result = isotp_tx_start(
        &tx_context, 0x600U, tx_payload,
        sizeof(tx_payload), 60000U, &first_tx_frame);

    can_message_t invalid_stmin_frame = make_flow_control(
        ISOTP_FLOW_STATUS_CTS, 0U, 0x80U);

    result = isotp_tx_process_flow_control(
        &tx_context, &invalid_stmin_frame, 60100U);

    TEST_ASSERT(result == ISOTP_RESULT_UNSUPPORTED_STMIN,
                "TX rejects reserved STmin value 0x80");

    TEST_ASSERT(tx_context.state == ISOTP_TX_IDLE,
                "TX resets after unsupported STmin");


    isotp_rx_init(&rx_context);

    uint8_t malformed_data[8] = {
        0x03U, 0x11U, 0x22U, 0x33U,
        0U, 0U, 0U, 0U
    };

    can_message_t malformed_frame =
        make_frame(0x600U, 9U, malformed_data);

    result = isotp_rx_process(
        &rx_context, &malformed_frame, 0x608U, 70000U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_INVALID_FRAME,
                "RX rejects CAN frame with DLC greater than eight");

    TEST_ASSERT(rx_context.state == ISOTP_RX_IDLE,
                "Malformed CAN frame does not start reception");


    isotp_rx_init(&rx_context);

    result = isotp_rx_process(
        &rx_context, &block_ff, 0x608U, 80000U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS,
                "RX starts transfer for malformed CF test");

    uint16_t received_before_short_cf = rx_context.received_length;
    uint8_t sequence_before_short_cf = rx_context.next_sequence_number;

    uint8_t short_cf_data[4] = {
        0x21U, 0x07U, 0x08U, 0x09U
    };

    can_message_t short_cf =
        make_frame(0x600U, 4U, short_cf_data);

    result = isotp_rx_process(
        &rx_context, &short_cf, 0x608U, 80100U,
        &flow_response, &flow_ready,
        received_payload, sizeof(received_payload), &received_length);

    TEST_ASSERT(result == ISOTP_RESULT_INVALID_FRAME,
                "RX rejects short non-final Consecutive Frame");

    TEST_ASSERT(rx_context.state == ISOTP_RX_RECEIVING &&
                rx_context.received_length == received_before_short_cf &&
                rx_context.next_sequence_number == sequence_before_short_cf,
                "Rejected short CF preserves active reception state");


    uint8_t multi_block_payload[21];
    for (uint8_t i = 0U; i < sizeof(multi_block_payload); i++)
    {
        multi_block_payload[i] = (uint8_t)(i + 1U);
    }

    can_message_t multi_block_first_frame;
    can_message_t multi_block_cf;
    can_message_t block_cts = make_flow_control(
        ISOTP_FLOW_STATUS_CTS, 1U, 0U);

    isotp_tx_init(&tx_context);

    result = isotp_tx_start(
        &tx_context, 0x600U, multi_block_payload,
        sizeof(multi_block_payload), 90000U,
        &multi_block_first_frame);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS,
                "TX starts 20-byte multi-block transfer");

    result = isotp_tx_process_flow_control(
        &tx_context, &block_cts, 90100U);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS,
                "TX accepts first block-size-one CTS");

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 90100U, &multi_block_cf);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                (multi_block_cf.data[0] & 0x0FU) == 1U,
                "TX sends first CF in negotiated block");

    TEST_ASSERT(tx_context.state == ISOTP_TX_WAIT_FLOW_CONTROL &&
                tx_context.sent_length == 13U,
                "TX pauses after one CF until another CTS");

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 90100U, &multi_block_cf);

    TEST_ASSERT(result == ISOTP_RESULT_UNEXPECTED_FRAME,
                "TX refuses CF transmission while awaiting CTS");

    result = isotp_tx_process_flow_control(
        &tx_context, &block_cts, 90200U);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                tx_context.state == ISOTP_TX_SENDING_CONSECUTIVE &&
                tx_context.block_counter == 0U,
                "TX resumes after second CTS and resets block counter");

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 90200U, &multi_block_cf);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS &&
                (multi_block_cf.data[0] & 0x0FU) == 2U,
                "TX sends second CF with next sequence number");

    TEST_ASSERT(tx_context.state == ISOTP_TX_WAIT_FLOW_CONTROL &&
                tx_context.sent_length == 20U,
                "TX pauses at second block boundary before final CF");

    result = isotp_tx_process_flow_control(
        &tx_context, &block_cts, 90300U);

    TEST_ASSERT(result == ISOTP_RESULT_IN_PROGRESS,
                "TX accepts third CTS for final block");

    result = isotp_tx_next_frame(
        &tx_context, 0x600U, 90300U, &multi_block_cf);

    TEST_ASSERT(result == ISOTP_RESULT_OK &&
                (multi_block_cf.data[0] & 0x0FU) == 3U,
                "TX sends final CF and completes multi-block transfer");

    TEST_ASSERT(tx_context.state == ISOTP_TX_IDLE,
                "TX returns to IDLE after multi-block completion");

    print_summary();

    return (tests_failed == 0U) ? 0 : 1;
}

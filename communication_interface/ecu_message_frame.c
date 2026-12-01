#include <stdlib.h>
#include <limits.h>
#include "ecu_message_frame.h"

#include <stdio.h>
#include <stddef.h>
#include <string.h>

static bool valid_integer_text(const char *text)
{
    if (text == NULL || *text == '\0') {
        return false;
    }

    if (*text == '-') {
        text++;

        if (*text == '\0') {
            return false;
        }
    }

    while (*text != '\0') {
        if (*text < '0' || *text > '9') {
            return false;
        }

        text++;
    }

    return true;
}
bool ecu_message_frame_encode(
    const ecu_message_frame_t *frame,
    char *output,
    uint32_t output_size
)
{
    int length;

    /* Validate pointers and buffer size. */
    if (frame == NULL ||
        output == NULL ||
        output_size == 0U) {
        return false;
    }

    /* Validate the ECU state string. */
    if (frame->state[0] == '\0' ||
        memchr(frame->state, '\0', sizeof(frame->state)) == NULL) {
        return false;
    }

    /* Construct the complete communication frame. */
    length = snprintf(
        output,
        output_size,
        ECU_FRAME_START
        "|TEMP=%ld"
        "|SPEED=%ld"
        "|STATE=%s"
        "|DIAG=%u"
        "|" ECU_FRAME_END,
        (long)frame->temperature_c,
        (long)frame->speed_kmh,
        frame->state,
        (unsigned int)frame->diagnostic_code
    );

    /* Reject formatting errors or truncated output. */
    if (length < 0 ||
        (uint32_t)length >= output_size) {
        output[0] = '\0';
        return false;
    }

    return true;
}

bool ecu_message_frame_decode(
    const char *input,
    ecu_message_frame_t *frame
)
{
    char state[12];
    char temperature_text[16];
    char speed_text[16];
    char diagnostic_text[4];

    char *end_pointer;
    long temperature;
    long speed;
    unsigned long diagnostic;

    const char *cursor;
    ecu_message_frame_t decoded;

    if (input == NULL || frame == NULL) {
        return false;
    }

    /* Verify frame boundaries. */
    if (strncmp(input, ECU_FRAME_START,
                strlen(ECU_FRAME_START)) != 0) {
        return false;
    }

    size_t input_length = strlen(input);
    size_t start_length = strlen(ECU_FRAME_START);
    size_t end_length = strlen(ECU_FRAME_END);

    if (input_length < start_length + end_length ||
        strcmp(input + input_length - end_length,
               ECU_FRAME_END) != 0) {
        return false;
    }

    /* Start parsing immediately after <START>|TEMP=. */
    cursor = input + start_length;

    if (strncmp(cursor, "|TEMP=", 6U) != 0) {
        return false;
    }

    cursor += 6U;

    /* Extract temperature field. */
    const char *field_start = cursor;

    while (*cursor != '\0' && *cursor != '|') {
        cursor++;
    }

    size_t field_length = (size_t)(cursor - field_start);

    if (field_length == 0U ||
        field_length >= sizeof(temperature_text)) {
        return false;
    }

    memcpy(temperature_text, field_start, field_length);
    temperature_text[field_length] = '\0';

    if (!valid_integer_text(temperature_text) ||
        *cursor == '\0') {
        return false;
    }

    temperature = strtol(temperature_text, &end_pointer, 10);

    if (*end_pointer != '\0' ||
        temperature < INT32_MIN ||
        temperature > INT32_MAX) {
        return false;
    }

    /* Extract speed field. */
    if (strncmp(cursor, "|SPEED=", 7U) != 0) {
        return false;
    }

    cursor += 7U;
    field_start = cursor;

    while (*cursor != '\0' && *cursor != '|') {
        cursor++;
    }

    field_length = (size_t)(cursor - field_start);

    if (field_length == 0U ||
        field_length >= sizeof(speed_text)) {
        return false;
    }

    memcpy(speed_text, field_start, field_length);
    speed_text[field_length] = '\0';

    if (!valid_integer_text(speed_text) ||
        *cursor == '\0') {
        return false;
    }

    speed = strtol(speed_text, &end_pointer, 10);

    if (*end_pointer != '\0' ||
        speed < INT32_MIN ||
        speed > INT32_MAX) {
        return false;
    }

    /* Extract state field. */
    if (strncmp(cursor, "|STATE=", 7U) != 0) {
        return false;
    }

    cursor += 7U;
    field_start = cursor;

    while (*cursor != '\0' && *cursor != '|') {
        cursor++;
    }

    field_length = (size_t)(cursor - field_start);

    if (field_length == 0U ||
        field_length >= sizeof(state) ||
        *cursor == '\0') {
        return false;
    }

    memcpy(state, field_start, field_length);
    state[field_length] = '\0';

    if (strcmp(state, "INIT") != 0 &&
        strcmp(state, "NORMAL") != 0 &&
        strcmp(state, "WARNING") != 0 &&
        strcmp(state, "FAULT") != 0) {
        return false;
    }

    /* Extract diagnostic field. */
    if (strncmp(cursor, "|DIAG=", 6U) != 0) {
        return false;
    }

    cursor += 6U;
    field_start = cursor;

    while (*cursor != '\0' && *cursor != '|') {
        cursor++;
    }

    field_length = (size_t)(cursor - field_start);

    if (field_length == 0U ||
        field_length >= sizeof(diagnostic_text)) {
        return false;
    }

    memcpy(diagnostic_text, field_start, field_length);
    diagnostic_text[field_length] = '\0';

    /* Diagnostic code must contain unsigned decimal digits only. */
    for (size_t i = 0U; i < field_length; i++) {
        if (diagnostic_text[i] < '0' ||
            diagnostic_text[i] > '9') {
            return false;
        }
    }

    diagnostic = strtoul(diagnostic_text, &end_pointer, 10);

    if (*end_pointer != '\0' || diagnostic > UINT8_MAX) {
        return false;
    }

    /* Verify exact final delimiter and reject trailing data. */
    if (strcmp(cursor, "|" ECU_FRAME_END) != 0) {
        return false;
    }

    /* Update destination only after all validation succeeds. */
    decoded.temperature_c = (int32_t)temperature;
    decoded.speed_kmh = (int32_t)speed;
    decoded.diagnostic_code = (uint8_t)diagnostic;

    strcpy(decoded.state, state);

    *frame = decoded;

    return true;
}




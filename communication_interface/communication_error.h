
#ifndef COMMUNICATION_ERROR_H
#define COMMUNICATION_ERROR_H

#include <stdint.h>

/* Communication error categories. */
typedef enum {
    COMM_ERROR_NONE = 0,
    COMM_ERROR_TX_FAILURE,
    COMM_ERROR_RX_OVERFLOW,
    COMM_ERROR_INVALID_FRAME,
    COMM_ERROR_TIMEOUT,
    COMM_ERROR_COUNT
} communication_error_t;

/* Initialize communication error monitoring. */
void communication_error_init(void);

/* Record a communication error. */
void communication_error_record(communication_error_t error);

/* Retrieve the count for a specific error. */
uint32_t communication_error_get_count(
    communication_error_t error
);

/* Retrieve the most recently recorded error. */
communication_error_t communication_error_get_last(void);

/* Clear all recorded error counters. */
void communication_error_clear(void);

#endif

#include <stdio.h>
#include <stdint.h>
#include "fault_event_logger.h"

int main(void)
{
    fault_event_t event;
    int failed = 0;

    fault_event_logger_init();

    for (uint32_t i = 0U; i < 10U; i++) {
        fault_event_logger_record(
            FAULT_EVENT_ACTIVATED,
            DIAG_TEMP_HIGH
        );
    }

    if (fault_event_logger_count() != FAULT_EVENT_CAPACITY) {
        printf("FAIL: Incorrect retained event count\n");
        failed++;
    }

    for (uint32_t i = 0U; i < FAULT_EVENT_CAPACITY; i++) {
        uint32_t expected_sequence = i + 2U;

        if (!fault_event_logger_get(i, &event) ||
            event.sequence != expected_sequence) {
            printf("FAIL: Incorrect event at index %u\n", i);
            failed++;
        }
    }

    if (failed == 0) {
        printf("PASS: Wraparound retains newest 8 events in order\n");
    }

    printf("Wraparound results: %d failure(s)\n", failed);
    return failed == 0 ? 0 : 1;
}

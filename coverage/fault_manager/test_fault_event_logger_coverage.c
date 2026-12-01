#include <stdio.h>
#include <stdint.h>
#include "fault_event_logger.h"

static int passed = 0;
static int failed = 0;

static void check(int condition, const char *name)
{
    if (condition) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s\n", name);
        failed++;
    }
}

int main(void)
{
    fault_event_t event;

    fault_event_logger_init();

    /* Invalid event type */
    fault_event_logger_record(
        (fault_event_type_t)99, DIAG_TEMP_HIGH);

    check(fault_event_logger_count() == 0U,
          "Reject invalid event type");

    /* Invalid diagnostic codes */
    fault_event_logger_record(
        FAULT_EVENT_ACTIVATED, DIAG_OK);

    fault_event_logger_record(
        FAULT_EVENT_ACTIVATED, (diagnostic_code_t)99);

    check(fault_event_logger_count() == 0U,
          "Reject invalid diagnostic codes");

    /* Invalid retrieval */
    check(!fault_event_logger_get(0U, NULL),
          "Reject null output pointer");

    check(!fault_event_logger_get(0U, &event),
          "Reject index when logger is empty");

    /* Fill event buffer beyond its capacity */
    fault_event_logger_init();

    for (uint32_t i = 0U; i < 10U; i++) {
        fault_event_logger_record(
            FAULT_EVENT_ACTIVATED, DIAG_TEMP_HIGH);
    }

    check(fault_event_logger_count() == FAULT_EVENT_CAPACITY,
          "Event count remains at buffer capacity");

    check(fault_event_logger_get(0U, &event) &&
          event.sequence == 2U,
          "Oldest event after buffer overwrite");

    check(fault_event_logger_get(7U, &event) &&
          event.sequence == 9U,
          "Newest event after buffer overwrite");

    check(!fault_event_logger_get(8U, &event),
          "Reject index beyond event count");

    printf("\nSupplementary event logger results: "
           "%d passed, %d failed\n", passed, failed);

    return failed == 0 ? 0 : 1;
}

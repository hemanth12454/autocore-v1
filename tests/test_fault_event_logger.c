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
    check(fault_event_logger_count() == 0U,
          "Initialization creates empty log");

    fault_event_logger_record(FAULT_EVENT_ACTIVATED,
                              DIAG_TEMP_HIGH);
    check(fault_event_logger_count() == 1U,
          "Record activation event");

    check(fault_event_logger_get(0U, &event) &&
          event.type == FAULT_EVENT_ACTIVATED &&
          event.code == DIAG_TEMP_HIGH &&
          event.sequence == 0U,
          "Retrieve first event");

    fault_event_logger_record(FAULT_EVENT_REPEATED,
                              DIAG_TEMP_HIGH);
    fault_event_logger_record(FAULT_EVENT_CLEARED,
                              DIAG_TEMP_HIGH);

    check(fault_event_logger_count() == 3U,
          "Record repeated and cleared events");

    check(fault_event_logger_get(1U, &event) &&
          event.type == FAULT_EVENT_REPEATED &&
          event.sequence == 1U,
          "Retrieve repeated event");

    check(fault_event_logger_get(2U, &event) &&
          event.type == FAULT_EVENT_CLEARED &&
          event.sequence == 2U,
          "Retrieve cleared event");

    check(!fault_event_logger_get(3U, &event),
          "Reject out-of-range index");

    check(!fault_event_logger_get(0U, NULL),
          "Reject null output pointer");

    fault_event_logger_record((fault_event_type_t)99,
                              DIAG_TEMP_HIGH);
    fault_event_logger_record(FAULT_EVENT_ACTIVATED,
                              DIAG_OK);
    fault_event_logger_record(FAULT_EVENT_ACTIVATED,
                              (diagnostic_code_t)99);

    check(fault_event_logger_count() == 3U,
          "Reject invalid event types and diagnostic codes");

    fault_event_logger_init();
    check(fault_event_logger_count() == 0U,
          "Reinitialization clears the log");

    printf("\nFault-event logger results: %d passed, %d failed\n",
           passed, failed);

    return failed == 0 ? 0 : 1;
}

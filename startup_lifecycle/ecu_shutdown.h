#ifndef ECU_SHUTDOWN_H
#define ECU_SHUTDOWN_H

#include <stdbool.h>

/* Request an orderly ECU shutdown. */
bool ecu_shutdown_request(void);

/* Complete the software shutdown sequence. */
bool ecu_shutdown_complete(void);

#endif

#include "ecu_shutdown.h"
#include "ecu_lifecycle.h"

bool ecu_shutdown_request(void)
{
    return ecu_lifecycle_request_shutdown();
}

bool ecu_shutdown_complete(void)
{
    return ecu_lifecycle_complete_shutdown();
}

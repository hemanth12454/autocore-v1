#include "ecu_startup.h"
#include <stddef.h>
#include "ecu_lifecycle.h"

#include "../sensor_acquisition.h"
#include "../sensor_types.h"

#include "../communication_interface/ecu_communication.h"
#include "../communication_interface/uart_driver.h"

#include "../watchdog_health_monitoring/system_health.h"
#include "../watchdog_health_monitoring/watchdog.h"

static bool register_watchdog_modules(
    const ecu_startup_config_t *config,
    uint32_t current_time_ms
)
{
    bool ecu_registered;
    bool sensor_registered;
    bool communication_registered;

    ecu_registered = system_health_register_module(
        WATCHDOG_MODULE_ECU,
        config->ecu_timeout_ms,
        current_time_ms
    );

    sensor_registered = system_health_register_module(
        WATCHDOG_MODULE_SENSOR,
        config->sensor_timeout_ms,
        current_time_ms
    );

    communication_registered = system_health_register_module(
        WATCHDOG_MODULE_COMMUNICATION,
        config->communication_timeout_ms,
        current_time_ms
    );

    return ecu_registered &&
           sensor_registered &&
           communication_registered;
}

static bool perform_startup_self_test(uint32_t current_time_ms)
{
    uint8_t test_byte = 0xA5U;
    uint8_t received_byte = 0U;

    vehicle_sensor_data_t sensor_data = {0};

    system_health_report_t report;

    /* Test the software UART transmit interface. */
    if (!uart_transmit_byte(test_byte)) {
        return false;
    }

    if (!uart_simulate_get_transmitted_byte(&received_byte) ||
        received_byte != test_byte) {
        return false;
    }

    /* Verify that both simulated sensors provide initial readings. */
    if (!sensor_acquisition_read(&sensor_data) ||
        !sensor_data.temperature.available ||
        !sensor_data.speed.available) {
        return false;
    }

    /* Verify that every registered watchdog module is healthy. */
    report = system_health_evaluate(current_time_ms);

    if (report.registered_modules != 3U ||
        report.healthy_modules != 3U ||
        report.timed_out_modules != 0U ||
        report.overall_status != SYSTEM_HEALTH_OK) {
        return false;
    }

    return true;
}

bool ecu_startup_run(
    const ecu_startup_config_t *config,
    uint32_t current_time_ms
)
{
    bool startup_ok;

    /* Begin a fresh lifecycle. */
    ecu_lifecycle_init();

    if (!ecu_lifecycle_begin_startup()) {
        return false;
    }

    /* Reject missing or invalid configuration. */
    if (config == NULL ||
        config->ecu_timeout_ms == 0U ||
        config->sensor_timeout_ms == 0U ||
        config->communication_timeout_ms == 0U) {

        (void)ecu_lifecycle_begin_self_test();
        (void)ecu_lifecycle_complete_self_test(false);
        return false;
    }

    /*
     * Initialize communication.
     * This also initializes the ECU application,
     * UART, communication error monitor and CAN bus.
     */
    ecu_communication_init();

    /* Initialize temperature and speed acquisition. */
    sensor_acquisition_init();

    /*
     * Initialize watchdog and health monitoring.
     * Do not call system_health_ecu_init() here:
     * it would initialize the ECU application again.
     */
    system_health_init();

    /* Register all required watchdog modules. */
    startup_ok = register_watchdog_modules(
        config,
        current_time_ms
    );

    if (!ecu_lifecycle_begin_self_test()) {
        return false;
    }

    /* Run software readiness checks only if registration succeeded. */
    if (startup_ok) {
        startup_ok = perform_startup_self_test(current_time_ms);
    }

    if (!ecu_lifecycle_complete_self_test(startup_ok)) {
        return false;
    }

    return startup_ok;
}

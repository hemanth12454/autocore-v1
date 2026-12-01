
#include "ecu_application.h"

#include <stddef.h>
#include <stdint.h>

#include "ecu_mode.h"
#include "ecu_state.h"
#include "fault_history.h"
#include "fault_manager.h"

#define WARNING_MATURATION_SAMPLES 3U

static uint8_t temperature_warning_count;
static uint8_t speed_warning_count;

static bool critical_fault_active(void);

static void reset_warning_counters(void)
{
    temperature_warning_count = 0U;
    speed_warning_count = 0U;
}

static void process_warning_maturation(diagnostic_code_t code)
{
    if (code == DIAG_TEMP_HIGH) {
        speed_warning_count = 0U;

        if (temperature_warning_count < WARNING_MATURATION_SAMPLES) {
            temperature_warning_count++;
        }

        if (temperature_warning_count >= WARNING_MATURATION_SAMPLES) {
            (void)fault_manager_report(DIAG_TEMP_HIGH);
        }
    }
    else if (code == DIAG_SPEED_HIGH) {
        temperature_warning_count = 0U;

        if (speed_warning_count < WARNING_MATURATION_SAMPLES) {
            speed_warning_count++;
        }

        if (speed_warning_count >= WARNING_MATURATION_SAMPLES) {
            (void)fault_manager_report(DIAG_SPEED_HIGH);
        }
    }
    else {
        reset_warning_counters();

        if (code != DIAG_OK) {
            (void)fault_manager_report(code);
        }
    }
}

static bool critical_fault_active(void)
{
    fault_record_t record;

    for (diagnostic_code_t code = DIAG_TEMP_HIGH;
         code <= DIAG_WATCHDOG_TIMEOUT;
         code = (diagnostic_code_t)(code + 1)) {

        if (fault_manager_get(code, &record) &&
            record.active &&
            record.severity == FAULT_SEVERITY_CRITICAL) {
            return true;
        }
    }

    return false;
}

void ecu_application_init(void)
{
    ecu_mode_init();
    fault_history_init();
    ecu_state_init();
    fault_manager_init();

    reset_warning_counters();
}

diagnostic_code_t ecu_application_process(
    int32_t temperature_c,
    int32_t speed_kmh)
{
    diagnostic_code_t code;

    /* Diagnose every sample immediately. */
    code = ecu_state_update(temperature_c, speed_kmh);

    /* Preserve every diagnostic result in history. */
    fault_history_record(code);

    /* Apply maturation only to warning-fault activation. */
    process_warning_maturation(code);

    /* ECU operating mode follows the immediate diagnostic. */
    ecu_mode_update(code);

    return code;
}

diagnostic_code_t ecu_application_process_sensor_data(
    const vehicle_sensor_data_t *data)
{
    diagnostic_code_t code;

    /* Reject a missing acquisition structure. */
    if (data == NULL) {
        reset_warning_counters();

        code = DIAG_TEMP_SENSOR_FAILURE;
        (void)fault_manager_report(code);
        ecu_state_set_fault();
        fault_history_record(code);
        ecu_mode_update(code);

        return code;
    }

    /* Check temperature sensor availability. */
    if (!data->temperature.available) {
        reset_warning_counters();

        code = DIAG_TEMP_SENSOR_FAILURE;
        (void)fault_manager_report(code);

        /* Also report speed failure if both sensors are unavailable. */
        if (!data->speed.available) {
            (void)fault_manager_report(
                DIAG_SPEED_SENSOR_FAILURE
            );
        }

        ecu_state_set_fault();
        ecu_mode_update(code);
        fault_history_record(code);

        return code;
    }

    /* Check speed sensor availability. */
    if (!data->speed.available) {
        reset_warning_counters();

        code = DIAG_SPEED_SENSOR_FAILURE;
        (void)fault_manager_report(code);

        ecu_state_set_fault();
        fault_history_record(code);
        ecu_mode_update(code);

        return code;
    }

    /* Both sensors are available: use normal ECU diagnostics. */
    return ecu_application_process(
        data->temperature.value,
        data->speed.value
    );
}

bool ecu_application_clear_fault(diagnostic_code_t code)
{
    return fault_manager_clear(code);
}

/* Milestone 7: ECU operating-mode interface. */

ecu_mode_t ecu_application_get_mode(void)
{
    return ecu_mode_get();
}

bool ecu_application_request_recovery(void)
{
    return ecu_mode_request_recovery(critical_fault_active());
}

void ecu_application_request_shutdown(void)
{
    ecu_mode_request_shutdown();
}


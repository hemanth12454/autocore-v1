#include <stdint.h>
#include <stddef.h>
#include "ecu_communication.h"
#include "ecu_can_interface.h"
#include "can_bus.h"

#include "ecu_application.h"
#include "ecu_state.h"
#include "ecu_status_message.h"
#include "uart_driver.h"
#include "communication_error.h"

static uint32_t previous_rx_overflow_count;

static const char *ecu_state_to_string(ecu_state_t state)
{
    switch (state) {
        case ECU_STATE_INIT:
            return "INIT";

        case ECU_STATE_NORMAL:
            return "NORMAL";

        case ECU_STATE_WARNING:
            return "WARNING";

        case ECU_STATE_FAULT:
            return "FAULT";

        default:
            return "UNKNOWN";
    }
}

void ecu_communication_init(void)
{
    ecu_application_init();
    uart_init();
    communication_error_init();
    can_bus_init();

    previous_rx_overflow_count = 0U;
}

diagnostic_code_t ecu_communication_process(
    const vehicle_sensor_data_t *data
)
{
    diagnostic_code_t diagnostic;

    if (data == NULL) {
        return DIAG_TEMP_SENSOR_FAILURE;
    }

    /* Detect newly occurring UART receive overflows. */
    uint32_t current_overflow_count =
        uart_get_rx_overflow_count();

    if (current_overflow_count >= previous_rx_overflow_count) {
    uint32_t new_overflows =
        current_overflow_count - previous_rx_overflow_count;

    for (uint32_t i = 0U; i < new_overflows; i++) {
        communication_error_record(COMM_ERROR_RX_OVERFLOW);
    }
} else {
    /* UART counter was reset. Start tracking from zero again. */
    previous_rx_overflow_count = 0U;

    for (uint32_t i = 0U; i < current_overflow_count; i++) {
        communication_error_record(COMM_ERROR_RX_OVERFLOW);
    }
}

previous_rx_overflow_count = current_overflow_count;

    /* Process sensor data through the ECU application. */
    diagnostic = ecu_application_process_sensor_data(data);

    /* Read the actual ECU state. */
    ecu_state_t state = ecu_state_get();
/* Transmit available sensor readings through CAN. */
(void)ecu_can_transmit_sensor_data(data);

/* Transmit ECU state and diagnostic status through CAN. */
(void)ecu_can_transmit_status(state, diagnostic);
    /* Prepare the ECU status message. */
    ecu_status_message_t message = {
        .temperature_c = data->temperature.value,
        .speed_kmh = data->speed.value,
        .temperature_available = data->temperature.available,
        .speed_available = data->speed.available,
        .state = ecu_state_to_string(state),
        .diagnostic = diagnostic_message(diagnostic)
    };

    /* Transmit the status message. */
    if (!ecu_status_message_transmit(&message)) {
        communication_error_record(COMM_ERROR_TX_FAILURE);
    }

    return diagnostic;
}

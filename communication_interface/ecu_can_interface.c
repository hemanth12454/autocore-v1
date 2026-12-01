#include "ecu_can_interface.h"

#include <stdint.h>
#include <stddef.h>

#include "can_ids.h"
#include "can_message.h"
#include "can_bus.h"

static bool transmit_int32_message(
    uint32_t identifier,
    int32_t value
)
{
    uint32_t raw_value = (uint32_t)value;

    can_message_t message = {
        .identifier = identifier,
        .data = {
            (uint8_t)(raw_value & 0xFFU),
            (uint8_t)((raw_value >> 8U) & 0xFFU),
            (uint8_t)((raw_value >> 16U) & 0xFFU),
            (uint8_t)((raw_value >> 24U) & 0xFFU)
        },
        .dlc = 4U,
        .extended_id = false
    };

    return can_bus_transmit(&message);
}

bool ecu_can_transmit_sensor_data(
    const vehicle_sensor_data_t *data
)
{
    bool success = true;

    if (data == NULL) {
        return false;
    }

    if (data->temperature.available) {
        if (!transmit_int32_message(
                CAN_ID_ENGINE_TEMPERATURE,
                data->temperature.value)) {
            success = false;
        }
    }

    if (data->speed.available) {
        if (!transmit_int32_message(
                CAN_ID_VEHICLE_SPEED,
                data->speed.value)) {
            success = false;
        }
    }

    return success;
}

bool ecu_can_transmit_status(
    ecu_state_t state,
    diagnostic_code_t diagnostic
)
{
    can_message_t status_message = {
        .identifier = CAN_ID_ECU_STATUS,
        .data = {(uint8_t)state},
        .dlc = 1U,
        .extended_id = false
    };

    can_message_t diagnostic_message = {
        .identifier = CAN_ID_DIAGNOSTIC_STATUS,
        .data = {(uint8_t)diagnostic},
        .dlc = 1U,
        .extended_id = false
    };

    bool status_success =
        can_bus_transmit(&status_message);

    bool diagnostic_success =
        can_bus_transmit(&diagnostic_message);

    return status_success && diagnostic_success;
}

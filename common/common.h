#ifndef _SAFITALK_COMMON_H
#define _SAFITALK_COMMON_H

#include <stdint.h>

/**
 * @brief Safitalk charging types
 */
typedef enum safitalk_charge_type {
    SAFITALK_CHARGE_TYPE_TIME,
    SAFITALK_CHARGE_TYPE_KWH,
}safitalk_charge_type_t;

/**
 * @brief Safitalk start charge command
 */
typedef struct safitalk_start_charge_cmd {
    safitalk_charge_type_t type;
    uint64_t duration_ms; 
    uint64_t kwh; /* Multiply by 100 to handle the decimals, will be reconverted at the charge controller*/
    uint64_t amount; /* Money the session was started for, multiplied by 100 like kwh. 0 if not known */
}safitalk_start_charge_cmd_t;


/**
 * @brief Telemetry data exposed through the safitalk interface heartbeat command
 * 
 */
typedef struct safitalk_heartbeat_telemetry {

    uint8_t firmware_version_major;
    uint8_t firmware_version_minor;
    uint8_t firmware_version_patch;
    uint8_t is_charging;
    uint32_t battery_voltage_mv;
    uint32_t battery_current_ma;
    uint32_t battery_soc;
    uint32_t battery_soh;
    uint32_t battery_cell_temp_c;
    uint32_t battery_env_temp_c;
    uint32_t meter_voltage_mv;
    uint32_t meter_current_ma;
    uint32_t meter_kwh;
    uint32_t meter_power_factor;
 
}safitalk_heartbeat_telemetry_t;


#endif //_SAFITALK_COMMON_H
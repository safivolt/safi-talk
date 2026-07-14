#include <data_interface.h>
#include <string.h>
#include <stdio.h>

template<typename T>
static inline void append_field(uint8_t *&p, const T &value)
{
    memcpy(p, &value, sizeof(T));
    p += sizeof(T);
}

template<typename T>
static inline bool extract_field(const uint8_t *&p, const uint8_t *end, T &value)
{
    if ((p + sizeof(T)) > end) {
        return false;
    }

    memcpy(&value, p, sizeof(T));
    p += sizeof(T);

    return true;
}

DataInterface::DataInterface(){

}

/**
 * @brief start charge packet format
 *  [1 byte (charge type) | 8 bytes (duration ms) | 8 bytes (kwh)]
 */
unsigned int DataInterface::create_charge_start_packet(safitalk_start_charge_cmd_t cmd, safitalk_data_packet_t &packet){

    /* Clear the packet buffer */
    memset(packet.data, 0, 256);

    memcpy(packet.data, &cmd.type, sizeof(uint8_t));
    memcpy(&packet.data[1], &cmd.duration_ms, sizeof(cmd.duration_ms));
    memcpy(&packet.data[(sizeof(uint8_t) + sizeof(cmd.duration_ms))], &cmd.kwh, sizeof(cmd.kwh));

    packet.len = sizeof(uint8_t) + sizeof(cmd.duration_ms) + sizeof(cmd.kwh);
    
    return SAFITALK_DATA_OK;
}


unsigned int DataInterface::parse_charge_start_packet(safitalk_data_packet_t packet, safitalk_start_charge_cmd_t &cmd){
    
    memset(&cmd, 0, sizeof(cmd));

    memcpy(&cmd.type, packet.data, sizeof(uint8_t));
    memcpy(&cmd.duration_ms, &packet.data[1], sizeof(cmd.duration_ms));
    memcpy(&cmd.kwh, &packet.data[(sizeof(uint8_t) + sizeof(cmd.duration_ms))], sizeof(cmd.kwh));

    return SAFITALK_DATA_OK;
}

unsigned int DataInterface::create_heartbeat_packet(safitalk_heartbeat_telemetry_t telemetry, safitalk_data_packet_t &packet){

    static_assert(sizeof(telemetry) <= sizeof(packet.data), "Heartbeat telemetry is too large for the data packet");

    /* Clear the packet buffer */
    memset(packet.data, 0, 256);

    uint8_t *p = packet.data;

    append_field(p, telemetry.firmware_version_major);
    append_field(p, telemetry.firmware_version_minor);
    append_field(p, telemetry.firmware_version_patch);
    append_field(p, telemetry.is_charging);

    append_field(p, telemetry.battery_voltage_mv);
    append_field(p, telemetry.battery_current_ma);
    append_field(p, telemetry.battery_soc);
    append_field(p, telemetry.battery_soh);
    append_field(p, telemetry.battery_cell_temp_c);
    append_field(p, telemetry.battery_env_temp_c);
    append_field(p, telemetry.meter_voltage_mv);
    append_field(p, telemetry.meter_current_ma);
    append_field(p, telemetry.meter_kwh);
    append_field(p, telemetry.meter_power_factor);

    packet.len = p - packet.data;

    return SAFITALK_DATA_OK;
}

unsigned int DataInterface::parse_heartbeat_packet(safitalk_data_packet_t packet, safitalk_heartbeat_telemetry_t &telemetry){

    memset(&telemetry, 0, sizeof(telemetry));


    const uint8_t *p   = packet.data;
    const uint8_t *end = packet.data + packet.len;

    if (!extract_field(p, end, telemetry.firmware_version_major) ||
        !extract_field(p, end, telemetry.firmware_version_minor) ||
        !extract_field(p, end, telemetry.firmware_version_patch) ||
        !extract_field(p, end, telemetry.is_charging) ||
        !extract_field(p, end, telemetry.battery_voltage_mv) ||
        !extract_field(p, end, telemetry.battery_current_ma) ||
        !extract_field(p, end, telemetry.battery_soc) ||
        !extract_field(p, end, telemetry.battery_soh) ||
        !extract_field(p, end, telemetry.battery_cell_temp_c) ||
        !extract_field(p, end, telemetry.battery_env_temp_c) ||
        !extract_field(p, end, telemetry.meter_voltage_mv) ||
        !extract_field(p, end, telemetry.meter_current_ma) ||
        !extract_field(p, end, telemetry.meter_kwh) ||
        !extract_field(p, end, telemetry.meter_power_factor))
    {
        return SAFITALK_DATA_INVALID_LENGTH;
    }

    return SAFITALK_DATA_OK;
}

DataInterface* DataInterface::get_instance(){
    static DataInterface data_interface;
    return &data_interface;
}

DataInterface::~DataInterface(){

}
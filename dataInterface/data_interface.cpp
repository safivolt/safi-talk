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
 *  [1 byte (charge type) | 8 bytes (duration ms) | 8 bytes (kwh) | 8 bytes (amount)]
 *
 * The amount was added later, so it is last: older firmware ignores it, and a packet from an older sender
 * is parsed with an amount of 0
 */
unsigned int DataInterface::create_charge_start_packet(safitalk_start_charge_cmd_t cmd, safitalk_data_packet_t &packet){

    /* Clear the packet buffer */
    memset(packet.data, 0, 256);

    uint8_t *p = packet.data;

    /* The charge type is sent as a single byte, regardless of the enum size */
    append_field(p, static_cast<uint8_t>(cmd.type));
    append_field(p, cmd.duration_ms);
    append_field(p, cmd.kwh);
    append_field(p, cmd.amount);

    packet.len = p - packet.data;

    return SAFITALK_DATA_OK;
}


unsigned int DataInterface::parse_charge_start_packet(safitalk_data_packet_t packet, safitalk_start_charge_cmd_t &cmd){
    
    memset(&cmd, 0, sizeof(cmd));

    const uint8_t *p   = packet.data;
    const uint8_t *end = packet.data + packet.len;

    uint8_t type = 0;

    if (!extract_field(p, end, type) ||
        !extract_field(p, end, cmd.duration_ms) ||
        !extract_field(p, end, cmd.kwh))
    {
        return SAFITALK_DATA_INVALID_LENGTH;
    }

    /* Left out by older senders, but not cut off halfway */
    if (p != end && !extract_field(p, end, cmd.amount)) {
        return SAFITALK_DATA_INVALID_LENGTH;
    }

    cmd.type = static_cast<safitalk_charge_type_t>(type);

    return SAFITALK_DATA_OK;
}

/**
 * @brief heartbeat command packet format (hub to controller)
 *  [8 bytes (price per kwh)]
 *
 * Older hubs send no data, which is parsed with a price of 0. Add new fields at the end only
 */
unsigned int DataInterface::create_heartbeat_data_packet(heartbeat_data_t data, safitalk_data_packet_t &packet){

    /* Clear the packet buffer */
    memset(packet.data, 0, 256);

    uint8_t *p = packet.data;

    append_field(p, data.price_per_kwh);

    packet.len = p - packet.data;

    return SAFITALK_DATA_OK;
}

unsigned int DataInterface::parse_heartbeat_data_packet(safitalk_data_packet_t packet, heartbeat_data_t &data){

    memset(&data, 0, sizeof(data));

    const uint8_t *p   = packet.data;
    const uint8_t *end = packet.data + packet.len;

    /* Left out by older hubs, but not cut off halfway */
    if (p != end && !extract_field(p, end, data.price_per_kwh)) {
        return SAFITALK_DATA_INVALID_LENGTH;
    }

    return SAFITALK_DATA_OK;
}

/**
 * @brief heartbeat response packet format (controller to hub)
 *  [4 x 1 byte (firmware major, minor, patch, is charging) | 10 x 4 bytes (battery and meter) | 1 byte (charging state) |
 *   4 bytes (battery serial)]
 *
 * The charging state and then the battery serial were added later, so they are last: older hubs ignore
 * them, and a packet from an older charger is parsed with SAFITALK_CHARGE_STATE_OK and a serial of 0.
 * Add new fields at the end only
 */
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
    append_field(p, telemetry.charging_state);
    append_field(p, telemetry.battery_serial);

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

    /* Left out by older chargers */
    if (p != end && !extract_field(p, end, telemetry.charging_state)) {
        return SAFITALK_DATA_INVALID_LENGTH;
    }

    if (p != end && !extract_field(p, end, telemetry.battery_serial)) {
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
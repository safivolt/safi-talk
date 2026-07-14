#include <data_interface.h>
#include <string.h>
#include <stdio.h>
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

DataInterface* DataInterface::get_instance(){
    static DataInterface data_interface;
    return &data_interface;
}

DataInterface::~DataInterface(){

}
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

    memcpy(packet.data, &cmd.type, sizeof(cmd.type));
    memcpy(&packet.data[1], &cmd.duration_ms, sizeof(cmd.duration_ms));
    memcpy(&packet.data[(sizeof(cmd.type) + sizeof(cmd.duration_ms))], &cmd.kwh, sizeof(cmd.kwh));

    packet.len = sizeof(cmd.type) + sizeof(cmd.duration_ms) + sizeof(cmd.kwh);

    printf("Created charge start packet, type %d, duration %llu ms, kwh %d\n", cmd.type, cmd.duration_ms, cmd.kwh );
    
    return SAFITALK_DATA_OK;
}


unsigned int DataInterface::parse_charge_start_packet(safitalk_data_packet_t packet, safitalk_start_charge_cmd_t &cmd){
    memset(&cmd, 0, sizeof(cmd));

    memcpy(&cmd.type, packet.data, sizeof(cmd.type));
    memcpy(&cmd.duration_ms, &packet.data[1], sizeof(cmd.duration_ms));
    memcpy(&cmd.kwh, &packet.data[(sizeof(cmd.type) + sizeof(cmd.duration_ms))], sizeof(cmd.kwh));

    printf("Parsed charge start packet, type %d, duration %llu ms, kwh %d\n", cmd.type, cmd.duration_ms, cmd.kwh );

    return SAFITALK_DATA_OK;
}

DataInterface* DataInterface::get_instance(){
    static DataInterface data_interface;
    return &data_interface;
}

DataInterface::~DataInterface(){

}
#ifndef _SAFITALK_DATA_INTERFACE_H
#define _SAFITALK_DATA_INTERFACE_H

#include <common.h>

/**
 * @brief Safitalk data interface errors
 */
enum safitalk_data_err : unsigned int {
    SAFITALK_DATA_OK,
    SAFITALK_DATA_INVALID_LENGTH,

};

/**
 * @brief Data packet for the safitalk_interface
 */
typedef struct safitalk_data_packet {
    uint8_t data[256];
    uint8_t len;
}safitalk_data_packet_t;

/**
 * @brief Data interface class
 * 
 */
class DataInterface {

    private:
        /**
         * @brief Construct a new Data Interface object
         * 
         */
        DataInterface();

    public:
        /**
         * @brief Create a charge start data packet
         * 
         * @param cmd start charge command
         * @param packet generated data packet for start charge
         * @return unsigned int operation error state
         */
        unsigned int create_charge_start_packet(safitalk_start_charge_cmd_t cmd, safitalk_data_packet_t &packet);

        /**
         * @brief parse a charge start packet
         * 
         * @param packet received data packet
         * @param cmd parsed command
         * @return unsigned int  operation error state
         */
        unsigned int parse_charge_start_packet(safitalk_data_packet_t packet, safitalk_start_charge_cmd_t &cmd);

        /**
         * @brief Create the data packet of a heartbeat command, sent by the hub
         * 
         * @param data data for the controller
         * @param packet generated data packet for the heartbeat command
         * @return unsigned int operation error state
         */
        unsigned int create_heartbeat_data_packet(heartbeat_data_t data, safitalk_data_packet_t &packet);

        /**
         * @brief parse the data packet of a heartbeat command, received by the controller
         * 
         * @param packet received data packet. May be empty: older hubs send no data
         * @param data parsed data, 0 for what was not sent
         * @return unsigned int operation error state
         */
        unsigned int parse_heartbeat_data_packet(safitalk_data_packet_t packet, heartbeat_data_t &data);

        /**
         * @brief Create a heartbeat data packet, the controller's response to a heartbeat command
         * 
         * @param telemetry heartbeat telemetry data
         * @param packet generated data packet for heartbeat
         * @return unsigned int operation error state
         */
        unsigned int create_heartbeat_packet(safitalk_heartbeat_telemetry_t telemetry, safitalk_data_packet_t &packet);

        /**
         * @brief parse a heartbeat packet
         * 
         * @param packet received data packet
         * @param telemetry parsed telemetry data
         * @return unsigned int operation error state
         */
        unsigned int parse_heartbeat_packet(safitalk_data_packet_t packet, safitalk_heartbeat_telemetry_t &telemetry);

        /**
         * @brief Get the default instance of the DataInterface
         * 
         * @return DataInterface* default instance of the DataInterface
         */
        static DataInterface* get_instance();

        /**
         * @brief Destroy the Data Interface object
         * 
         */
        ~DataInterface();


};



#endif //_SAFITALK_DATA_INTERFACE_H
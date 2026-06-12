#ifndef _SAFITALK_INTERFACE_H
#define _SAFITALK_INTERFACE_H

#include <stdint.h>

#include <hardware_interface.h>

/**
 * @brief SafiTalk context structure
 */
typedef struct safitalk_ctx{
    unsigned int state;
}safitalk_ctx_t;

/**
 * @brief Safitalk operation commands
 */
typedef enum safitalk_commands{
    SAFITALK_CMD_HEARTBEAT,
    SAFITALK_CMD_CHARGE_STATUS,
    SAFITALK_CMD_START_CHARGING,
    SAFITALK_CMD_STOP_CHARGING,
    SAFITALK_CMD_ACK,
    SAFITALK_CMD_NACK,
}safitalk_comands_t;


/**
 * @brief Safitalk error codes
 */
enum safitalk_error_codes : unsigned int {
    SAFITALK_OK,
    SAFITALK_ERROR_OPEN,
    SAFITALK_ERROR_CLOSE,
    SAFITALK_ERROR_TRANSMIT,
    SAFITALK_ERROR_RETREIVE_DATA,
    SAFITALK_ERROR_CRC,
    SAFITALK_ERROR_DATA_NOT_FOUND,
    SAFITALK_ERROR_DATA_READ,
    SAFITALK_ERROR_RESPONSE_TOO_SHORT,
};

/**
 * @brief Callback to get data to transmit through safitalk interface;
 */
typedef unsigned int (*safitalk_tx_callback)(uint8_t* data, uint8_t &len);

/**
 * @brief Safitalk command context
 */
typedef struct safitalk_cmd_ctx{
    safitalk_comands_t command;
    uint64_t device_uid;
    uint64_t session_uid;
    safitalk_tx_callback tx_cb;
    uint8_t tx_len;
}safitalk_cmd_ctx_t;

/**
 * @brief Receive context of a safitalk frame
 */
typedef struct safitalk_rx_ctx {
    unsigned int op;
    uint64_t device_uid;
    uint64_t session_uid;
    uint8_t data[256];
    uint8_t data_len;
}safitalk_rx_ctx_t;

/**
 * @brief Safitalk interface class
 */
class SafiTalkInterface {

    private:

        /**
         * Default constructor
         */
        SafiTalkInterface();

        /**
         * Calculate crc32 for a given array of bytes
         * @param data buffer to calculate crc from
         * @param length length of buffer
         * @return calculated crc32
         */
        uint32_t calculateCRC32(uint8_t* data, uint8_t length);

        /**
         * Interface to handle hardware communication
         */
        AbstractHardwareInterface* _hw_interface = nullptr;

    protected:
        /**
         * @brief Generate a random 8 byte UID
         * 
         * @return uint64_t unique_uid
         */
        uint64_t generate_uid();

    public:

        /**
         * @brief Destroy the Safitalk Interface object
         * 
         */
        ~SafiTalkInterface();

        /**
         * @brief Open a connection to the SafiTalk interface
         * 
         * @return unsigned int operation error state
         */
        unsigned int open();

        /**
         * @brief Transmit a data packet through the safitalk interface
         * 
         * @param ctx safitalk command context
         * @return unsigned int operation status
         */
        unsigned int transmit_frame(safitalk_cmd_ctx_t &ctx);

        /**
         * @brief Check whether there is an available frame to read
         * 
         * @return true 
         * @return false 
         */
        bool frame_available();

        /**
         * @brief receive a data frame from the safitalk interface
         * 
         * @param ctx safitalk receive context
         * @return unsigned int operation status
         */
        unsigned int receive_frame(safitalk_rx_ctx_t &ctx);
        
        /**
         * @brief Close connection to the SafiTalk interface
         * 
         * @return unsigned int 
         */
        unsigned int close();

        /**
         * @brief Get the instance of safitalk interface
         * 
         * @return SafiTalkInterface* default instance of SafiTalkInterface
         */
        static SafiTalkInterface* get_instance();

};


#endif //_SAFITALK_PROTOCOL_INTERFACE_H
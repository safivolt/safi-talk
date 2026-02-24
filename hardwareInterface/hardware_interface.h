#ifndef _SAFITALK_HARDWARE_INTERFACE_H
#define _SAFITALK_HARDWARE_INTERFACE_H

#include <stdint.h>

enum hw_interface_error_code : unsigned int {
    HW_INT_OK = 0,
    HW_INT_ERROR_OPEN ,
    HW_INT_ERROR_CLOSE ,
    HW_INT_ERROR_READ ,
    HW_INT_ERROR_WRITE,
    HW_INT_ERROR_CONFIG
};

class AbstractHardwareInterface {

    public:
        /**
         * @brief Open a connection to the hardware interface
         * 
         * @return unsigned int negative error code on failure, 0 on success
         */
        virtual unsigned int open() = 0;

        /**
         * @brief write data to the hardware interface
         * 
         * @param data_buffer data to write
         * @param data_length length of data to write
         * @return unsigned int negative error code on failure, number of bytes written on success
         */
        virtual unsigned int write(uint8_t *data_buffer, uint16_t data_length) = 0;

        /**
         * @brief read data from the pysical layer device
         * 
         * @param data_buffer data buffer to store read data
         * @param data_length size of data buffer
         * @return unsigned int negative error code on failure, number of bytes read on success
         */
        virtual unsigned int read(uint8_t *data_buffer, uint16_t data_length) = 0;

        /**
         * @brief Pass configuration information to your hardware interface
         * 
         * @param data configuration data
         * @param cmd config_type
         */
        virtual unsigned int ioctl(void* data, unsigned int cmd){ return 0;}

        /**
         * @brief Check if data is available to read
         * 
         * @return true 
         * @return false 
         */
        virtual bool rx_available() = 0;

        /**
         * @brief Close the connection to the HW_INTsical layer device
         * 
         * @return unsigned int negative error code on failure, 0 on success
         */
        virtual unsigned int close() = 0;

        /**
        * @brief Write a byte to the receive buffer, this is used by the receive callback
        * 
        * @param byte 
        */
        virtual void write_rx_buffer(uint8_t byte){return;}

        /**
         * @brief Get the default instance object
         * 
         * @return AbstractHardwareInterface* default instance of AbstractHardwareInterface
         */
        static AbstractHardwareInterface* get_default_instance();

};

#endif //_SAFITALK_HARDWARE_INTERFACE_H
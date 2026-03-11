#ifndef _SAFITALK_UNIX_UART_INTERFACE_H
#define _SAFITALK_UNIX_UART_INTERFACE_H

#include <termios.h>
#include <string>
#include <stddef.h>

#include <hardware_interface.h>

#define  UART_BUFFER_MAX_SIZE 256

enum unix_hw_interface_config : unsigned int {
    UNIX_HW_WRITE_BUFFER,
};

class UnixUartInterface : public AbstractHardwareInterface {

private:

    static int _uart;

    /**
     * Store whether port is open or closed. This prevents opening an already open port
     */
    bool _port_is_open;

    /**
     * @brief Linux serial port
     */
    char _serial_port[50];

    /**
     * @brief Buffer to store the received bytes
     */
    uint8_t _rx_buffer[UART_BUFFER_MAX_SIZE];

    /**
     * @brief Points to the current position of the rx buffer
     */
    uint8_t _rx_buffer_index;

    /**
     * clear underlying RX buffer
     */
    void clear_buffer();

    /**
    * @brief Write a byte to the receive buffer, this is used by the receive callback
    * 
    * @param byte 
    */
    void write_rx_buffer(uint8_t byte);
    
public:

    /**
    * Default constructor
    */
    UnixUartInterface(const char* serial);

    /**
     * @brief Open the UART connection
     * @return unsigned int uart_error_code
     */
    unsigned int open() override;

    /**
     * @brief Write data to UART
     * 
     * @param data_buffer Buffer containing data to write
     * @param data_length Length of data to write
     * @return unsigned int Number of bytes written
     */
    unsigned int write(uint8_t* data_buffer, uint16_t data_length) override;

    /**
     * @brief Read data from UART
     * 
     * @param data_buffer Buffer to store read data
     * @param data_length Length of data to read
     * @return unsigned int Number of bytes read
     */
    unsigned int read(uint8_t* data_buffer, uint16_t data_length) override;

    /**
     * @brief Pass configuration information to your hardware interface
     * 
     * @param data configuration data
     * @param cmd config_type
     */
    unsigned int ioctl(void* data, unsigned int cmd) override;

    /**
     * @brief Check if data is available to read
     * 
     * @return true 
     * @return false 
     */
    bool rx_available() override;

    /**
     * @brief Close the UART connection
     * 
     * @return unsigned int uart_error_code
     */
    unsigned int close() override;

    /**
     * Callback executed when a new byte is received
    */
    static void rx_callback();

};


#endif //_SAFITALK_UNIX_UART_INTERFACE_H
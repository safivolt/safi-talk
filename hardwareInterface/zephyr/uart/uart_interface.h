#ifndef _SAFITALK_ZEPHYR_UART_INTERFACE_H
#define _SAFITALK_ZEPHYR_UART_INTERFACE_H

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>

#include <hardware_interface.h>

#define UART_BUFFER_MAX_SIZE 256


class ZephyrUartInterface  : public AbstractHardwareInterface {

    private:

        /** 
         * @brief Pointer to the UART device structure
         */
        struct device *uart_device;

        /**
         * @brief RS485 driver enable (DE) pin, high = driver on. nullptr when not used
         */
        const struct device *de_device;
        uint32_t de_pin;

        /**
         * @brief RS485 receiver enable (RE) pin, low = receiver on. nullptr when not used
         */
        const struct device *re_device;
        uint32_t re_pin;

        /**
         * @brief Drive the RS485 transceiver for sending: receiver off, driver on
         *
         * @return unsigned int HW_INT_OK or HW_INT_ERROR_WRITE
         */
        unsigned int set_transmit_mode();

        /**
         * @brief Release the bus and listen: driver off, receiver on
         *
         * @return unsigned int HW_INT_OK or HW_INT_ERROR_WRITE
         */
        unsigned int set_receive_mode();

        /**
         * @brief Wait until the last byte has left the UART shift register
         *
         * @return unsigned int HW_INT_OK or HW_INT_ERROR_WRITE
         */
        unsigned int wait_tx_complete();


         /**
         * @brief RX buffer for UART communication
         * 
         */
        uint8_t rx_buffer[UART_BUFFER_MAX_SIZE];

        /**
         * @brief Index to track the position in the RX buffer
         * 
         */
        volatile uint16_t rx_buffer_index = 0;

        /**
         * @brief Uptime in ms when the last byte was received, used to find the end of a frame
         */
        volatile uint32_t last_rx_ms = 0;


        /**
         * @brief Clear the contents of the RX buffer
         * 
         */
        void clear_rx_buffer();



    public:
       
         /**
         * @brief Construct a new Uart object
         * 
         * @param uart_device Pointer to the UART device structure
         * @param de_device GPIO port of the RS485 DE pin, nullptr if there is none
         * @param de_pin RS485 DE pin number
         * @param re_device GPIO port of the RS485 RE pin, nullptr if there is none
         * @param re_pin RS485 RE pin number
         */
        ZephyrUartInterface(struct device *uart_device,
                            const struct device *de_device = nullptr, uint32_t de_pin = 0,
                            const struct device *re_device = nullptr, uint32_t re_pin = 0);

        /**
         * @brief Open the UART connection
         * 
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
        unsigned int write(uint8_t *data_buffer, uint16_t data_length) override;

        /**
         * @brief Read data from UART
         * 
         * @param data_buffer Buffer to store read data
         * @param data_length Length of data to read
         * @return unsigned int Number of bytes read
         */
        unsigned int read(uint8_t *data_buffer, uint16_t data_length) override;

        /**
         * @brief Check if a complete burst is available: data followed by a quiet line, or a full buffer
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
         * @brief UART interrupt callback function
         * 
         * @param dev Pointer to the UART device structure
         * @param user_data User data pointer (not used)
         */
        static void serial_cb(const struct device *dev, void *user_data);

};


#endif //_SAFITALK_ZEPHYR_UART_INTERFACE_H
#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>

#include <uart_interface.h>

LOG_MODULE_REGISTER(safitalk_uart, LOG_LEVEL_DBG);


ZephyrUartInterface::ZephyrUartInterface(struct device *uart_device) : uart_device(uart_device) {
    
}

unsigned int ZephyrUartInterface::open() {

    if (!device_is_ready(this->uart_device)) {
        LOG_ERR("UART device not found!");
        return PHY_ERROR_OPEN;
    } 

    /* configure interrupt and callback to receive data */
    int ret = uart_irq_callback_user_data_set(this->uart_device, serial_cb, this);

    if (ret < 0) {
        if (ret == -ENOTSUP) {
            LOG_ERR("Interrupt-driven UART API support not enabled\n");
        } else if (ret == -ENOSYS) {
            LOG_ERR("UART device does not support interrupt-driven API\n");
        } else {
            LOG_ERR("Error setting UART callback: %d\n", ret);
        }
        return PHY_ERROR_OPEN;
    }

    uart_irq_rx_enable( this->uart_device);

    return PHY_OK;
}


unsigned int ZephyrUartInterface::write(uint8_t *data_buffer, uint16_t data_length) {

    clear_rx_buffer();

    for (uint16_t i = 0; i < data_length; i++) {
        uart_poll_out(this->uart_device, data_buffer[i]);
    }

    return data_length;
}


unsigned int ZephyrUartInterface::read(uint8_t *data_buffer, uint16_t data_length) {

    if(this->rx_buffer_index == 0) {
        LOG_ERR("Rx buffer empty");
        return PHY_ERROR_READ;
    }

    if(data_length < this->rx_buffer_index) {
        LOG_ERR("buffer size too small, provided %d bytes, available data %d bytes", data_length, this->rx_buffer_index);
        return PHY_ERROR_READ;
    }

   memset(data_buffer, 0, data_length);
   memcpy( (char *) data_buffer,  (char *) this->rx_buffer, this->rx_buffer_index);

    return this->rx_buffer_index;
}

bool ZephyrUartInterface::rx_available() {

    return this->rx_buffer_index > 0;
}

void ZephyrUartInterface::clear_rx_buffer() {

    memset(this->rx_buffer, 0, UART_BUFFER_MAX_SIZE);
    this->rx_buffer_index = 0;
}

unsigned int ZephyrUartInterface::close() {

    uart_irq_rx_disable(this->uart_device);
    uart_irq_callback_user_data_set(this->uart_device, NULL, NULL);

    return 0;
}

void ZephyrUartInterface::serial_cb(const struct device *dev, void *user_data) {

    Uart* self = static_cast<Uart*>(user_data);

    uint8_t recv_char;

    if(!uart_irq_update(dev)) {
        return;
    }

    if(!uart_irq_rx_ready(dev)) {
        return;
    }

    while (uart_fifo_read(dev, &recv_char, 1) == 1) {
        if(self->rx_buffer_index < UART_BUFFER_MAX_SIZE) {
            self->rx_buffer[self->rx_buffer_index++] = recv_char;
        } else {
            LOG_WRN("RX buffer overflow, character discarded");
        }
    }
}

AbstractHardwareInterface* AbstractHardwareInterface::get_default_instance()
{
    static ZephyrUartInterface zephyr_uart_interface;
    return &zephyr_uart_interface;
}
#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#include <uart_interface.h>

LOG_MODULE_REGISTER(safitalk_uart, LOG_LEVEL_DBG);

/* Longest wait for the last byte to leave the UART once write() has queued it */
#define UART_TX_COMPLETE_TIMEOUT_US 10000

/* The line must be quiet this long before the received bytes are handed over as one frame */
#define UART_RX_FRAME_GAP_MS 10


ZephyrUartInterface::ZephyrUartInterface(struct device *uart_device,
                                         const struct device *de_device, uint32_t de_pin,
                                         const struct device *re_device, uint32_t re_pin) :
    uart_device(uart_device),
    de_device(de_device), de_pin(de_pin),
    re_device(re_device), re_pin(re_pin) {

}

/* Raw levels: RE high = receiver off, DE high = driver on. Also configures the pin as an output */
static int rs485_pin_set(const struct device *port, uint32_t pin, bool high) {

    if (port == nullptr) {
        return 0;
    }

    return gpio_pin_configure(port, (gpio_pin_t)pin, high ? GPIO_OUTPUT_HIGH : GPIO_OUTPUT_LOW);
}

unsigned int ZephyrUartInterface::set_transmit_mode() {

    /* Receiver off first, so that our own frame is not received */
    if (rs485_pin_set(re_device, re_pin, true) != 0 ||
        rs485_pin_set(de_device, de_pin, true) != 0) {
        LOG_ERR("Failed to switch RS485 to transmit");
        return HW_INT_ERROR_WRITE;
    }

    return HW_INT_OK;
}

unsigned int ZephyrUartInterface::set_receive_mode() {

    /* Release the bus first. Try both pins even if one fails */
    int de_ret = rs485_pin_set(de_device, de_pin, false);
    int re_ret = rs485_pin_set(re_device, re_pin, false);

    if (de_ret != 0 || re_ret != 0) {
        LOG_ERR("Failed to switch RS485 to receive");
        return HW_INT_ERROR_WRITE;
    }

    return HW_INT_OK;
}

unsigned int ZephyrUartInterface::wait_tx_complete() {

    /* Busy wait: the last byte takes about 90 us at 115200 baud, far less than a tick */
    uint32_t waited_us = 0;
    int ret;

    /* 1 = complete, 0 = still sending, negative = not supported */
    while ((ret = uart_irq_tx_complete(this->uart_device)) == 0) {

        if (waited_us >= UART_TX_COMPLETE_TIMEOUT_US) {
            LOG_ERR("Timed out waiting for UART transmission to complete");
            return HW_INT_ERROR_WRITE;
        }

        k_busy_wait(5);
        waited_us += 5;
    }

    if (ret < 0) {
        LOG_ERR("Failed to check UART transmission status: %d", ret);
        return HW_INT_ERROR_WRITE;
    }

    return HW_INT_OK;
}

unsigned int ZephyrUartInterface::open() {

    if (!device_is_ready(this->uart_device)) {
        LOG_ERR("UART device not found!");
        return HW_INT_ERROR_OPEN;
    }

    if ((de_device != nullptr && !device_is_ready(de_device)) ||
        (re_device != nullptr && !device_is_ready(re_device))) {
        LOG_ERR("RS485 DE/RE GPIO not ready");
        return HW_INT_ERROR_OPEN;
    }

    /* Listen by default */
    if (set_receive_mode() != HW_INT_OK) {
        return HW_INT_ERROR_OPEN;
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
        return HW_INT_ERROR_OPEN;
    }

    uart_irq_rx_enable( this->uart_device);

    return HW_INT_OK;
}


unsigned int ZephyrUartInterface::write(uint8_t *data_buffer, uint16_t data_length) {

    clear_rx_buffer();

    const bool rs485 = (de_device != nullptr || re_device != nullptr);

    if (rs485 && set_transmit_mode() != HW_INT_OK) {
        set_receive_mode();
        LOG_ERR("Error in tx mode");
        return 0;
    }

    k_msleep(50);

    for (uint16_t i = 0; i < data_length; i++) {
        uart_poll_out(this->uart_device, data_buffer[i]);
    }

    if (rs485) {
        /* uart_poll_out() returns while the last byte is still sending: switching now would cut it off */
        unsigned int tx_ret = wait_tx_complete();

        /* Back to receive at once, so that the start of the reply is not missed */
        if (set_receive_mode() != HW_INT_OK || tx_ret != HW_INT_OK) {
            return 0;
        }
    }

    return data_length;
}


unsigned int ZephyrUartInterface::read(uint8_t *data_buffer, uint16_t data_length) {

    if(this->rx_buffer_index == 0) {
        LOG_ERR("Rx buffer empty");
        return 0;
    }

    if(data_length < this->rx_buffer_index) {
        LOG_ERR("buffer size too small, provided %d bytes, available data %d bytes", data_length, this->rx_buffer_index);
        return 0;
    }

    memset(data_buffer, 0, data_length);

    /* Consume the bytes, so that noise or a bad frame does not end up in front of the next one */
    unsigned int key = irq_lock();
    uint16_t len = this->rx_buffer_index;
    memcpy(data_buffer, this->rx_buffer, len);
    this->rx_buffer_index = 0;
    irq_unlock(key);

    return len;
}

bool ZephyrUartInterface::rx_available() {

    if (this->rx_buffer_index == 0) {
        return false;
    }

    return this->rx_buffer_index >= UART_BUFFER_MAX_SIZE ||
           (k_uptime_get_32() - this->last_rx_ms) >= UART_RX_FRAME_GAP_MS;
}

void ZephyrUartInterface::clear_rx_buffer() {

    memset(this->rx_buffer, 0, UART_BUFFER_MAX_SIZE);
    this->rx_buffer_index = 0;
}

unsigned int ZephyrUartInterface::close() {

    uart_irq_rx_disable(this->uart_device);
    uart_irq_callback_user_data_set(this->uart_device, NULL, NULL);

    return HW_INT_OK;
}

void ZephyrUartInterface::serial_cb(const struct device *dev, void *user_data) {

    ZephyrUartInterface* self = static_cast<ZephyrUartInterface*>(user_data);

    uint8_t recv_char;

    if(!uart_irq_update(dev)) {
        return;
    }

    if(!uart_irq_rx_ready(dev)) {
        return;
    }

    while (uart_fifo_read(dev, &recv_char, 1) == 1) {
        self->last_rx_ms = k_uptime_get_32();

        if(self->rx_buffer_index < UART_BUFFER_MAX_SIZE) {
            self->rx_buffer[self->rx_buffer_index] = recv_char;
            self->rx_buffer_index = self->rx_buffer_index + 1;
        } else {
            LOG_WRN("RX buffer overflow, character discarded");
        }
    }
}

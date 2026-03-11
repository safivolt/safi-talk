
#include <hardware_interface.h>
#include <uart_interface.h>

#include <stdio.h>
#include <unistd.h>         //Used for UART
#include <fcntl.h>          //Used for UART
#include <termios.h>        //Used for UART
#include <thread>
#include <cassert>


#define INVALID_FD_RETURN   -1

int UnixUartInterface::_uart = INVALID_FD_RETURN;

UnixUartInterface::UnixUartInterface()
{
    /**
     * @brief [TODO] pass the port name as a parameter
     * 
     */
}

unsigned int UnixUartInterface::open()
{
    static bool initialized = false;

    if (!initialized) {

        _uart = ::open("/dev/tty.usbserial-DN00918V", O_RDWR | O_NOCTTY | O_NDELAY);

        if (_uart == INVALID_FD_RETURN) {
            printf("ERROR opening serial port\n");
            return HW_INT_ERROR_OPEN;
        }

        struct termios options;

        tcgetattr(_uart, &options);
        options.c_cflag = B115200 | CS8 | CLOCAL | CREAD;         //<Set baud rate, enable receiver
        options.c_iflag = IGNPAR;
        options.c_oflag = 0;
        options.c_lflag = 0;
        tcflush(_uart, TCIFLUSH);
        tcsetattr(_uart, TCSANOW, &options);

        std::thread rx_recv_cb(rx_callback);

        rx_recv_cb.detach();
        initialized = true;

        printf("Successfully initialized serial port\n");
    }

    return HW_INT_OK;

}

void UnixUartInterface::clear_buffer()
{
    memset(this->_rx_buffer, 0, UART_BUFFER_MAX_SIZE);
    this->_rx_buffer_index = 0;
}


bool UnixUartInterface::rx_available()
{
    return this->_rx_buffer_index > 0;

}

void UnixUartInterface::rx_callback()
{
    char c;
    int bytesRead = 0;

    if (_uart == INVALID_FD_RETURN) {
        return;
    }

    while (true) {
        bytesRead = ::read(_uart, &c, 1);
        if (bytesRead > 0) {
            AbstractHardwareInterface::get_default_instance()->ioctl(&c, UNIX_HW_WRITE_BUFFER);
        }
    }
}


unsigned int UnixUartInterface::write(uint8_t* data_buffer, uint16_t data_length)
{
    clear_buffer();

    ssize_t bytes_written = 0;

    if (_uart == INVALID_FD_RETURN) {
        return 0;
    }

    bytes_written = ::write(_uart, data_buffer, data_length);

    return bytes_written;
}

void UnixUartInterface::write_rx_buffer(uint8_t byte){
    this->_rx_buffer[_rx_buffer_index++] = byte;
}


unsigned int UnixUartInterface::ioctl(void* data, unsigned int cmd){

    switch(cmd){
        case UNIX_HW_WRITE_BUFFER:
            write_rx_buffer( *static_cast<uint8_t*>(data));
            return HW_INT_OK;
        default:
            return HW_INT_OK;
    };

    return HW_INT_ERROR_CONFIG;
}

unsigned int UnixUartInterface::read(uint8_t* data_buffer, uint16_t data_length)
{

    if(this->_rx_buffer_index == 0) {
        printf("Rx buffer empty\n");
        return 0;
    }

    if(data_length < this->_rx_buffer_index) {
        printf("buffer size too small, provided %d bytes, available data %d bytes\n", data_length, this->_rx_buffer_index);
        return 0;
    }

   memset(data_buffer, 0, data_length);
   memcpy( (char *) data_buffer,  (char *) this->_rx_buffer, this->_rx_buffer_index);

    return this->_rx_buffer_index;
}

unsigned int UnixUartInterface::close(){

    return HW_INT_OK;
}

AbstractHardwareInterface* AbstractHardwareInterface::get_default_instance()
{
    static UnixUartInterface hardware_interface;
    return &hardware_interface;
}
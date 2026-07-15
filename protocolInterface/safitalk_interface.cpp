#ifdef __ZEPHYR__
#include <zephyr/random/random.h>
#endif

#if defined(__linux__) || defined(__APPLE__)
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#endif

#include <stdio.h>

#include <safitalk_interface.h>
#include <uart_interface.h>

#define SAFITALK_OP_LEN 1
#define SAFITALK_DEVICE_UID_LEN 8
#define SAFITALK_SESSION_UID_LEN 8
#define SAFITALK_CRC_LEN 4
#define SAFITALK_LEN_BYTE 1
#define SAFITALK_CMD_BYTES (SAFITALK_OP_LEN + SAFITALK_DEVICE_UID_LEN + SAFITALK_SESSION_UID_LEN + SAFITALK_LEN_BYTE + SAFITALK_CRC_LEN)
#define SAFITALK_MIN_CMD_LEN 22

#define SAFITALK_TX_FRAME_OP_INDEX 0
#define SAFITALK_TX_FRAME_DEVICE_UID_START_INDEX 1
#define SAFITALK_TX_FRAME_SESSION_UID_START_INDEX 9
#define SAFITALK_TX_FRAME_LEN_INDEX 17
#define SAFITALK_TX_FRAME_DATA_START_INDEX 18


#define SAFITALK_FRAME_BUFFER_MAX_SIZE 256
static uint8_t safitalk_tx_frame_buffer[SAFITALK_FRAME_BUFFER_MAX_SIZE];
static uint8_t safitalk_rx_frame_buffer[SAFITALK_FRAME_BUFFER_MAX_SIZE];

static uint64_t xorshift64(){

    static uint64_t state = 0x9E3779B97F4A7C15ULL;

    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;

    return state;
}

SafiTalkInterface::SafiTalkInterface(){

}

unsigned int SafiTalkInterface::open(){

    _hw_interface = AbstractHardwareInterface::get_default_instance();

    if(_hw_interface == nullptr){
        return SAFITALK_ERROR_OPEN;
    }

    if(_hw_interface->open() != HW_INT_OK){
        return SAFITALK_ERROR_OPEN;
    }
 
    return SAFITALK_OK;
}

/**
 * @brief Transmit Frame
 *  _______________________________________________________________________________________________________________
 * [OP (1 byte) | DEVICE UID (8 bytes) | SESSION UID (8 bytes) | LEN (1 byte) | DATA (LEN bytes) | CRC32 (4 bytes) ]
 *  _______________________________________________________________________________________________________________
 */

unsigned int SafiTalkInterface::transmit_frame(safitalk_cmd_ctx_t &ctx){

    uint8_t data_bytes = 0;

    if(ctx.tx_cb != nullptr){

        if(ctx.tx_cb(safitalk_tx_frame_buffer, data_bytes) != SAFITALK_OK){
            return SAFITALK_ERROR_RETREIVE_DATA;
        }

    }

    uint8_t tx_frame[SAFITALK_CMD_BYTES + data_bytes];

    if(ctx.session_uid == 0) ctx.session_uid = generate_uid();

    tx_frame[SAFITALK_TX_FRAME_OP_INDEX] = ctx.command;
    memcpy(&tx_frame[SAFITALK_TX_FRAME_DEVICE_UID_START_INDEX], &ctx.device_uid, sizeof(ctx.device_uid));
    memcpy(&tx_frame[SAFITALK_TX_FRAME_SESSION_UID_START_INDEX], &ctx.session_uid, sizeof(ctx.session_uid));
    tx_frame[SAFITALK_TX_FRAME_LEN_INDEX] = data_bytes;

    if(data_bytes > 0){
        memcpy(&tx_frame[SAFITALK_TX_FRAME_DATA_START_INDEX], safitalk_tx_frame_buffer, data_bytes);
    }

    uint32_t crc = 0;

    crc =  calculateCRC32(tx_frame, (SAFITALK_TX_FRAME_DATA_START_INDEX + data_bytes));

    if(crc == 0){
        return SAFITALK_ERROR_CRC;
    }

    memcpy(&tx_frame[SAFITALK_TX_FRAME_DATA_START_INDEX + data_bytes], &crc, sizeof(crc));

    // for(int i = 0; i < sizeof(tx_frame); i++){
    //     printf("%02X ", tx_frame[i]);
    // }
    // printf("\n");

    unsigned int ret = _hw_interface->write(tx_frame, sizeof(tx_frame));

    if(ret == 0){
        return SAFITALK_ERROR_TRANSMIT;
    }

    ctx.tx_len = sizeof(tx_frame);
     
    return SAFITALK_OK;
}

bool SafiTalkInterface::frame_available(){
    return _hw_interface->rx_available();
}

/**
 * @brief Receive Frame
 *  _______________________________________________________________________________________________________________
 * [OP (1 byte) | DEVICE UID (8 bytes) | SESSION UID (8 bytes) | LEN (1 byte) | DATA (LEN bytes) | CRC32 (4 bytes) ]
 *  _______________________________________________________________________________________________________________
 */
unsigned int SafiTalkInterface::receive_frame(safitalk_rx_ctx_t &ctx){

    /* Check whether there is data to read in the hardware interface */
    if(!_hw_interface->rx_available()){
        return SAFITALK_ERROR_DATA_NOT_FOUND;
    }

    int ret = _hw_interface->read(safitalk_rx_frame_buffer, sizeof(safitalk_rx_frame_buffer));

    if(ret  == 0){
        return SAFITALK_ERROR_DATA_READ;
    }

    /* Canfirm that the response len is more than the minimum required response lenth */
    if(ret < SAFITALK_MIN_CMD_LEN){
        return SAFITALK_ERROR_RESPONSE_TOO_SHORT;
    }

    /* validate crc */
    uint8_t data_bytes = safitalk_rx_frame_buffer[SAFITALK_TX_FRAME_LEN_INDEX];

    uint32_t calculated_crc =  calculateCRC32(safitalk_rx_frame_buffer, (SAFITALK_TX_FRAME_DATA_START_INDEX + data_bytes));

    uint32_t received_crc = 0;

    memcpy(&received_crc, &safitalk_rx_frame_buffer[SAFITALK_TX_FRAME_DATA_START_INDEX + data_bytes], sizeof(received_crc));

    if(received_crc == 0){
        return SAFITALK_ERROR_CRC;
    }

    if(calculated_crc != received_crc){
        return SAFITALK_ERROR_CRC;
    }

    ctx.op = safitalk_rx_frame_buffer[SAFITALK_TX_FRAME_OP_INDEX];
    memcpy(&ctx.device_uid, &safitalk_rx_frame_buffer[SAFITALK_TX_FRAME_DEVICE_UID_START_INDEX], sizeof(ctx.device_uid));
    memcpy(&ctx.session_uid, &safitalk_rx_frame_buffer[SAFITALK_TX_FRAME_SESSION_UID_START_INDEX], sizeof(ctx.session_uid));

    ctx.data_len = 0;

    if(data_bytes > 0){
        memcpy(ctx.data, &safitalk_rx_frame_buffer[SAFITALK_TX_FRAME_DATA_START_INDEX], data_bytes);
        ctx.data_len = data_bytes;
    }

    return SAFITALK_OK;
}


unsigned int SafiTalkInterface::close(){

    return SAFITALK_OK;

}

const uint32_t CRC32_POLYNOMIAL = 0xEDB88320;
uint32_t SafiTalkInterface::calculateCRC32(uint8_t *data, uint8_t length) {

    uint32_t crc = 0xFFFFFFFF;  // Initial CRC value

    for (int i = 0; i < length; i++) {
        crc ^= static_cast<uint32_t>(data[i]);
        for (int j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ CRC32_POLYNOMIAL;
            } else {
                crc >>= 1;
            }
        }
    }

    return ~crc;  // Final XOR and bit inversion
}


uint64_t SafiTalkInterface::generate_uid(){

    uint64_t value = 0;

#ifdef __ZEPHYR__

    /* Zephyr hardware entropy */
    value = sys_rand64_get();

    if(value != 0){
        return value;
    }

    return xorshift64();

#elif defined(__linux__) || defined(__APPLE__)

    /* Unix entropy source */
    int fd = ::open("/dev/urandom", O_RDONLY);
    if (fd >= 0)
    {
        ssize_t r = read(fd, &value, sizeof(value));
        ::close(fd);

        if (r == sizeof(value))
            return value;
    }

    return xorshift64();

#else

    /* Bare metal fallback */
    return xorshift64();

#endif
}

SafiTalkInterface::~SafiTalkInterface(){

}

SafiTalkInterface* SafiTalkInterface::get_instance(){

    static SafiTalkInterface _safitalk_interface;
    return &_safitalk_interface;
}
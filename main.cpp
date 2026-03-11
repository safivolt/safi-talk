#include <iostream>
#include <safitalk_interface.h>
#include <stdio.h>

unsigned int charge_start_data(uint8_t* data, uint8_t &len){
    uint8_t test[] = {0x05, 0x06, 0x07, 0x08,0x09, 0x0A};
    len = 6;

    memcpy(data, test, len);
    return SAFITALK_OK;
}

int main(){

    SafiTalkInterface *_protocol_interface = SafiTalkInterface::get_instance();

    if(_protocol_interface->open() != SAFITALK_OK){
        printf("Failed to open the protocol interface\n");
        return -1;
    }

    safitalk_cmd_ctx_t ctx = {
        .command = SAFITALK_CMD_START_CHARGING,
        .device_uid = 0xc0ffee01,
        .session_uid = 0x00000000,
        .tx_cb = charge_start_data,
    };


    if(_protocol_interface->transmit_frame(ctx) != SAFITALK_OK){
        printf("failed to transit the Safitalk frame\n");
        return -1;
    }

    return 0;
}
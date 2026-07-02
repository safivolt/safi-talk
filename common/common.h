#ifndef _SAFITALK_COMMON_H
#define _SAFITALK_COMMON_H

#include <stdint.h>

/**
 * @brief Safitalk charging types
 */
typedef enum safitalk_charge_type {
    SAFITALK_CHARGE_TYPE_TIME,
    SAFITALK_CHARGE_TYPE_KWH,
}safitalk_charge_type_t;

/**
 * @brief Safitalk start charge command
 */
typedef struct safitalk_start_charge_cmd {
    safitalk_charge_type_t type;
    uint64_t duration_ms; 
    uint64_t kwh; /* Multiply by 100 to handle the decimals, will be reconverted at the charge controller*/
}safitalk_start_charge_cmd_t;

#endif //_SAFITALK_COMMON_H
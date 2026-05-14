#ifndef STM32F429I_DISCOVERY_GYROSCOPE_H
#define STM32F429I_DISCOVERY_GYROSCOPE_H

#include <stdint.h>

/** GYRO Status enumeration from BSP. */
typedef enum {
    GYRO_OK = 0,
    GYRO_ERROR = 1,
    GYRO_TIMEOUT = 2
} GYRO_StatusTypeDef;

GYRO_StatusTypeDef BSP_GYRO_Init(void);
void BSP_GYRO_GetXYZ(float *pfData);

#endif

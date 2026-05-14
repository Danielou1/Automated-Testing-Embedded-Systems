#ifndef BSP_MOCK_H
#define BSP_MOCK_H

#include "stm32f429i_discovery_gyroscope.h"

void bsp_mock_reset(void);
void bsp_mock_set_gyro_init_result(GYRO_StatusTypeDef result);
void bsp_mock_set_gyro_xyz(float x, float y, float z);

#endif

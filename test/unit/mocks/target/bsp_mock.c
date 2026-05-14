#include "bsp_mock.h"
#include <string.h>

static GYRO_StatusTypeDef gyro_init_result = GYRO_OK;
static float gyro_xyz[3] = {0.0f, 0.0f, 0.0f};

void bsp_mock_reset(void)
{
    gyro_init_result = GYRO_OK;
    memset(gyro_xyz, 0, sizeof(gyro_xyz));
}

void bsp_mock_set_gyro_init_result(GYRO_StatusTypeDef result)
{
    gyro_init_result = result;
}

void bsp_mock_set_gyro_xyz(float x, float y, float z)
{
    gyro_xyz[0] = x;
    gyro_xyz[1] = y;
    gyro_xyz[2] = z;
}

GYRO_StatusTypeDef __wrap_BSP_GYRO_Init(void)
{
    return gyro_init_result;
}

void __wrap_BSP_GYRO_GetXYZ(float *pfData)
{
    pfData[0] = gyro_xyz[0];
    pfData[1] = gyro_xyz[1];
    pfData[2] = gyro_xyz[2];
}

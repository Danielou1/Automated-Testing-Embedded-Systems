/**
 * @file gyro.c
 * @brief Gyroscope driver — thin adapter around the STM32F429I-Discovery BSP.
 * @ingroup drivers
 *
 * The BSP initialises SPI5 internally (L3GD20 or I3G4250D depending on board
 * revision). This driver simply wraps BSP_GYRO_Init() and BSP_GYRO_GetXYZ().
 */
#include "gyro.h"

#include "stm32f429i_discovery_gyroscope.h"

/**
 * @brief Initialise the on-board gyroscope via BSP.
 *
 * @return true on success, false on BSP error.
 */
static bool gyro_driver_init(void) { return (BSP_GYRO_Init() == GYRO_OK); }

/**
 * @brief Read angular rates from the gyroscope.
 *
 * The BSP returns values in mdps (millidegrees per second). This function
 * converts to dps by dividing by 1000.
 *
 * @param x  Output: angular rate around X axis in dps.
 * @param y  Output: angular rate around Y axis in dps.
 * @param z  Output: angular rate around Z axis in dps.
 * @return true (BSP_GYRO_GetXYZ has no error return).
 */
static bool gyro_read_xyz_impl(float *x, float *y, float *z) {
    float raw[3];
    BSP_GYRO_GetXYZ(raw);

    *x = raw[0] / 1000.0f;
    *y = raw[1] / 1000.0f;
    *z = raw[2] / 1000.0f;
    return true;
}

/** Real gyroscope driver instance. */
GyroInterface_t gyro = {
    .init     = gyro_driver_init,
    .read_xyz = gyro_read_xyz_impl,
};

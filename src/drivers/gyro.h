/**
 * @file gyro.h
 * @brief Gyroscope driver interface — angular rate readings via BSP.
 * @ingroup drivers
 */
#ifndef GYRO_H
#define GYRO_H

#include <stdbool.h>

/**
 * @brief Gyroscope driver interface (mockable via function pointers).
 */
typedef struct {
    bool (*init)(void);                             /**< Initialise gyroscope (BSP owns SPI5) */
    bool (*read_xyz)(float *x, float *y, float *z); /**< Read angular rates in dps */
} GyroInterface_t;

/** Real gyroscope driver instance. */
extern GyroInterface_t gyro;

#endif /* GYRO_H */

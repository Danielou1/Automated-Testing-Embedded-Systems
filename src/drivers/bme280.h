/**
 * @file bme280.h
 * @brief BME280 temperature/humidity/pressure driver interface.
 * @ingroup drivers
 *
 * @defgroup drivers Peripheral Drivers
 * @brief Hardware abstraction for on-board sensors, actuators, and storage.
 * @{
 */
#ifndef DRIVER_BME280_H
#define DRIVER_BME280_H

#include <stdbool.h>

/** @name Threshold exceeded bitmask bits */
/** @{ */
#define BME280_THRESH_TEMP_HIGH (1U << 0) /**< Temperature above threshold */
#define BME280_THRESH_HUM_HIGH (1U << 1)  /**< Humidity above threshold */
#define BME280_THRESH_PRES_LOW (1U << 2)  /**< Pressure below threshold */
/** @} */

/**
 * @brief BME280 driver interface (mockable via function pointers).
 */
typedef struct {
    bool (*init)(void);                                     /**< Initialise I2C + sensor */
    bool (*read_temperature)(float *out);                   /**< Read temperature in deg C */
    bool (*read_humidity)(float *out);                      /**< Read relative humidity in % */
    bool (*read_pressure)(float *out);                      /**< Read pressure in hPa */
    bool (*read_all)(float *temp, float *hum, float *pres); /**< Read all three */
} Bme280Interface_t;

/** Real BME280 driver instance. */
extern Bme280Interface_t bme280;

#endif /* DRIVER_BME280_H */
/** @} */

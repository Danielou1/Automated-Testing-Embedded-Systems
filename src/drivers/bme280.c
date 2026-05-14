/**
 * @file bme280.c
 * @brief BME280 driver — adapter between the Bosch API and the weather station interface.
 * @ingroup drivers
 *
 * Uses I2C in forced mode: each read triggers a single measurement cycle,
 * waits for completion, and returns compensated float values.
 * Owns I2C3 peripheral init (PA8/PC9).
 */
#include "bme280.h"

#include "bme280_bosch.h"
#include "stm32f4xx_hal.h"

/** I2C 7-bit address shifted left for HAL (SDO tied to GND -> 0x76). */
#define BME280_I2C_ADDR_HAL (BME280_I2C_ADDR_PRIM << 1)

static struct bme280_dev dev;           /**< Bosch BME280 device context (read/write/delay callbacks + intf). */
static struct bme280_settings settings; /**< Active sensor settings — oversampling + IIR filter coefficient. */
static I2C_HandleTypeDef hi2c3;         /**< HAL handle for the I2C3 peripheral used to talk to the BME280. */

/* ---- Bosch API platform callbacks --------------------------------------- */

/**
 * @brief I2C read callback for the Bosch BME280 API.
 *
 * @param reg_addr  Register address to read from.
 * @param reg_data  Buffer to store read data.
 * @param len       Number of bytes to read.
 * @param intf_ptr  Unused (we use the module-level static handle).
 * @return 0 on success, non-zero on failure.
 */
static int8_t bme280_i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr) {
    (void) intf_ptr;
    if (HAL_I2C_Mem_Read(&hi2c3, BME280_I2C_ADDR_HAL, reg_addr, I2C_MEMADD_SIZE_8BIT, reg_data, (uint16_t) len,
                         HAL_MAX_DELAY) != HAL_OK) {
        return -1;
    }
    return 0;
}

/**
 * @brief I2C write callback for the Bosch BME280 API.
 *
 * @param reg_addr  Register address to write to.
 * @param reg_data  Data buffer to write.
 * @param len       Number of bytes to write.
 * @param intf_ptr  Unused (we use the module-level static handle).
 * @return 0 on success, non-zero on failure.
 */
static int8_t bme280_i2c_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t len, void *intf_ptr) {
    (void) intf_ptr;
    if (HAL_I2C_Mem_Write(&hi2c3, BME280_I2C_ADDR_HAL, reg_addr, I2C_MEMADD_SIZE_8BIT, (uint8_t *) reg_data,
                          (uint16_t) len, HAL_MAX_DELAY) != HAL_OK) {
        return -1;
    }
    return 0;
}

/**
 * @brief Delay callback for the Bosch BME280 API.
 *
 * @param period    Delay in microseconds.
 * @param intf_ptr  Unused.
 */
static void bme280_delay_us(uint32_t period, void *intf_ptr) {
    (void) intf_ptr;
    uint32_t ms = (period + 999U) / 1000U;
    if (ms == 0) {
        ms = 1;
    }
    HAL_Delay(ms);
}

/* ---- I2C3 peripheral init ----------------------------------------------- */

/**
 * @brief Initialise I2C3 on PA8 (SCL) / PC9 (SDA), AF4, 100 kHz standard mode.
 *
 * PA8/PC9 are free of conflicts with the LCD (LTDC) and SDRAM (FMC) BSPs,
 * unlike the I2C1 pin options (PB6/PB7/PB8/PB9) which are all claimed.
 *
 * @pre APB1 clock = 45 MHz (from system_clock.c).
 * @return true on success, false on HAL error.
 */
static bool bme280_i2c_init(void) {
    __HAL_RCC_I2C3_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* PA8 = I2C3_SCL (AF4, open-drain, internal pull-up) */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = GPIO_PIN_8;
    gpio.Mode = GPIO_MODE_AF_OD;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF4_I2C3;
    HAL_GPIO_Init(GPIOA, &gpio);

    /* PC9 = I2C3_SDA (AF4, open-drain, internal pull-up) */
    gpio.Pin = GPIO_PIN_9;
    HAL_GPIO_Init(GPIOC, &gpio);

    hi2c3.Instance = I2C3;
    hi2c3.Init.ClockSpeed = 100000;
    hi2c3.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c3.Init.OwnAddress1 = 0;
    hi2c3.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c3.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c3.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c3.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&hi2c3) != HAL_OK) {
        return false;
    }
    return true;
}

/* ---- Interface implementations ------------------------------------------ */

/**
 * @brief Perform a single forced-mode read of all sensor data.
 *
 * @param temp  Output: temperature in degrees Celsius.
 * @param hum   Output: relative humidity in percent.
 * @param pres  Output: pressure in hPa.
 * @return true on success, false on any Bosch API error.
 */
static bool bme280_read_all_impl(float *temp, float *hum, float *pres) {
    if (bme280_set_sensor_mode(BME280_POWERMODE_FORCED, &dev) != BME280_OK) {
        return false;
    }

    uint32_t delay_us;
    bme280_cal_meas_delay(&delay_us, &settings);
    dev.delay_us(delay_us, dev.intf_ptr);

    struct bme280_data comp_data;
    if (bme280_get_sensor_data(BME280_ALL, &comp_data, &dev) != BME280_OK) {
        return false;
    }

    *temp = (float) comp_data.temperature;
    *hum = (float) comp_data.humidity;
    *pres = (float) comp_data.pressure;
    return true;
}

/**
 * @brief Initialise I2C3 peripheral and the BME280 sensor via the Bosch API.
 *
 * @return true on success, false on failure.
 */
static bool bme280_driver_init(void) {
    if (!bme280_i2c_init()) {
        return false;
    }

    dev.intf = BME280_I2C_INTF;
    dev.read = bme280_i2c_read;
    dev.write = bme280_i2c_write;
    dev.delay_us = bme280_delay_us;
    dev.intf_ptr = &hi2c3;

    if (bme280_init(&dev) != BME280_OK) {
        return false;
    }

    settings.osr_t = BME280_OVERSAMPLING_2X;
    settings.osr_h = BME280_OVERSAMPLING_1X;
    settings.osr_p = BME280_OVERSAMPLING_16X;
    settings.filter = BME280_FILTER_COEFF_16;

    uint8_t desired = BME280_SEL_OSR_TEMP | BME280_SEL_OSR_HUM | BME280_SEL_OSR_PRESS | BME280_SEL_FILTER;
    if (bme280_set_sensor_settings(desired, &settings, &dev) != BME280_OK) {
        return false;
    }

    return true;
}

/**
 * @brief Read temperature only (calls read_all internally).
 *
 * @param out  Output: temperature in degrees Celsius.
 * @return true on success.
 */
static bool bme280_read_temperature_impl(float *out) {
    float hum;
    float pres;
    return bme280_read_all_impl(out, &hum, &pres);
}

/**
 * @brief Read humidity only (calls read_all internally).
 *
 * @param out  Output: relative humidity in percent.
 * @return true on success.
 */
static bool bme280_read_humidity_impl(float *out) {
    float temp;
    float pres;
    return bme280_read_all_impl(&temp, out, &pres);
}

/**
 * @brief Read pressure only (calls read_all internally).
 *
 * @param out  Output: pressure in hPa.
 * @return true on success.
 */
static bool bme280_read_pressure_impl(float *out) {
    float temp;
    float hum;
    return bme280_read_all_impl(&temp, &hum, out);
}

/** Real BME280 driver instance. */
Bme280Interface_t bme280 = {
    .init = bme280_driver_init,
    .read_temperature = bme280_read_temperature_impl,
    .read_humidity = bme280_read_humidity_impl,
    .read_pressure = bme280_read_pressure_impl,
    .read_all = bme280_read_all_impl,
};

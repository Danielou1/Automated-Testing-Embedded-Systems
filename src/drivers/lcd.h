/**
 * @file lcd.h
 * @brief LCD display driver — ILI9341 via BSP LTDC + SDRAM framebuffer.
 * @ingroup drivers
 */
#ifndef LCD_H
#define LCD_H

#include "reset.h"

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Data structure for LCD display updates.
 *
 * Assembled by the caller (task_lcd) from g_status — the LCD driver has no
 * dependency on the application layer's Status_t.
 */
typedef struct {
    const char   *state_name;              /**< Human-readable system state string */
    uint32_t      uptime_s;                /**< System uptime in seconds */
    float         temperature;             /**< Temperature in degrees Celsius */
    float         humidity;                /**< Relative humidity in percent */
    float         pressure;                /**< Pressure in hPa */
    uint8_t       threshold_mask;          /**< Bitmask of exceeded thresholds */
    float         gyro_x_dps;              /**< Gyro X angular rate in dps */
    float         gyro_y_dps;              /**< Gyro Y angular rate in dps */
    float         gyro_z_dps;              /**< Gyro Z angular rate in dps */
    bool          shock_detected;          /**< Shock detection flag */
    uint8_t       config_source;           /**< 0 = flash, 1 = default (ConfigSource_t) */
    uint16_t      fan_rpm;                 /**< Measured fan speed in RPM */
    uint8_t       fan_duty;                /**< Current PWM duty cycle (0–100 %) */
    bool          fan_pid_active;          /**< true while PID loop is running */
    uint8_t       fault_countdown_s;       /**< Seconds until FAULT auto-reset (0 if not in FAULT) */
    bool          bme280_ok;               /**< BME280 sensor present (drives FAULT screen FAIL/OK) */
    bool          gyro_ok;                 /**< Gyro sensor present (drives FAULT screen FAIL/OK) */
    ResetReason_t last_reset_reason; /**< Last reset reason for persistent footer */
} LcdDisplayData_t;

/**
 * @brief Initialise BSP LCD (LTDC, SDRAM, ILI9341).
 *
 * @return true on success, false on failure.
 */
bool lcd_driver_init(void);

/**
 * @brief Update the LCD display with current system data.
 *
 * @param data  Pointer to display data struct.
 */
void lcd_update(const LcdDisplayData_t *data);

#endif /* LCD_H */

/**
 * @file config.h
 * @brief System configuration — per-module parameter structs, defaults, and flash persistence.
 * @ingroup app
 */
#ifndef CONFIG_H
#define CONFIG_H

#include "FreeRTOS.h"
#include "can_protocol.h"
#include "semphr.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Configuration source indicator.
 */
typedef enum {
    CONFIG_FROM_FLASH   = 0x00, /**< Configuration loaded from flash (CRC valid) */
    CONFIG_FROM_DEFAULT = 0x01, /**< Using compile-time defaults (flash CRC failed or first boot) */
} ConfigSource_t;

/** Periodic config write-back interval in ms. */
#define CONFIG_WRITE_INTERVAL_MS 30000U

/**
 * @brief BME280 configuration section.
 */
typedef struct {
    uint16_t sample_interval_ms;      /**< Measurement interval in ms (default 5000) */
    float    temp_threshold_high;     /**< High temperature alarm in deg C */
    float    humidity_threshold_high; /**< High humidity alarm in %RH */
    float    pressure_threshold_low;  /**< Low pressure alarm in hPa */
} ConfigBme280_t;

/**
 * @brief Gyroscope configuration section.
 */
typedef struct {
    uint16_t sample_interval_ms;  /**< Sample interval in ms (default 100) */
    float    shock_threshold_dps; /**< Shock angular rate alarm in deg/s (default 200) */
} ConfigGyro_t;

/**
 * @brief Fan configuration section.
 */
typedef struct {
    uint16_t target_rpm;            /**< Desired fan speed in RPM */
    float    pid_kp;                /**< PID proportional gain */
    float    pid_ki;                /**< PID integral gain */
    float    pid_kd;                /**< PID derivative gain */
    uint8_t  safe_state_duty_cycle; /**< Fixed PWM duty cycle in SAFE_STATE (0–100 %) */
} ConfigFan_t;

/**
 * @brief Flash configuration section.
 */
typedef struct {
    uint16_t log_interval_s; /**< Config write-back check interval in seconds */
} ConfigFlash_t;

/**
 * @brief Complete system configuration.
 */
typedef struct {
    ConfigBme280_t bme280; /**< BME280 sensor parameters */
    ConfigGyro_t   gyro;   /**< Gyroscope parameters */
    ConfigFan_t    fan;    /**< Fan PID control parameters */
    ConfigFlash_t  flash;  /**< Flash persistence parameters */
} Config_t;

/** Global configuration instance. */
extern Config_t g_config;

/** Mutex protecting g_config access between task_config and task_can_rx. */
extern SemaphoreHandle_t g_config_mutex;

/**
 * @brief Initialise configuration with design defaults.
 */
void config_init(void);

/**
 * @brief Load config from flash sector 12. Falls back to defaults on CRC failure.
 *
 * @post g_status.system.config_source and g_status.flash.write_cycles updated.
 */
void config_load_from_flash(void);

/**
 * @brief Save current config to flash sector 12.
 *
 * @retval true  Flash erase + write succeeded.
 * @retval false Flash operation failed.
 *
 * @post g_status.flash.write_cycles and g_status.flash.last_write_ok updated.
 */
bool config_save_to_flash(void);

/**
 * @brief Look up a config field by ID.
 *
 * @param[in]  id          Config identifier.
 * @param[out] field_ptr   Set to point at the config field in g_config.
 * @param[out] field_size  Set to the field size in bytes.
 *
 * @retval true  Descriptor found.
 * @retval false Unknown config ID.
 */
bool config_get_descriptor(ConfigId_t id, void **field_ptr, uint8_t *field_size);

/**
 * @brief Mark config as modified (needs flash write).
 */
void config_set_dirty(void);

/**
 * @brief Check and clear dirty flag.
 *
 * @retval true  Config was dirty (flag is now cleared).
 * @retval false Config was not dirty.
 */
bool config_check_and_clear_dirty(void);

#endif /* CONFIG_H */

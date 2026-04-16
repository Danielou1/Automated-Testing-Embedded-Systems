/**
 * @file status.h
 * @brief Runtime status — aggregated sensor, CAN, flash, and system state.
 * @ingroup app
 *
 * @section status_locking Locking discipline
 *
 * `g_status` uses a hybrid locking model:
 *
 * - **Atomic scalar fields** are declared `volatile` and accessed without
 *   any mutex. On Cortex-M4 all aligned ≤32-bit loads/stores are atomic;
 *   readers never observe a torn value. The `volatile` qualifier prevents
 *   the compiler from caching or reordering the access across tasks.
 *     - `system.state`, `system.last_reset_reason`,
 *       `system.config_source` (all enum/u8)
 *     - `system.uptime_s` (u32)
 *     - `log.entry_count` (u16)
 *
 * - **Section mutexes** guard groups of fields that must be read as a
 *   coherent snapshot (one writer updates several related values together,
 *   a reader must see all-old or all-new):
 *     - `g_status_bme280_mutex` → `bme280.*`
 *     - `g_status_gyro_mutex`   → `gyro.*`
 *     - `g_status_fan_mutex`    → `fan.*`
 *     - `g_status_flash_mutex`  → `flash.*`
 *
 * - **Exceptions**:
 *     - `task_lcd` reads multiple sections without taking any mutex. Display
 *       tearing is cosmetic and accepted; taking five locks every 500 ms
 *       would be pointless.
 *     - `bme280.sensor_ok` and `gyro.sensor_ok` are also read lock-free
 *       from the SELFTEST state (scalar booleans, atomic). Writers still
 *       update them under the section mutex so that a section-mutex reader
 *       observes a coherent snapshot of the whole section.
 *
 * `g_config` keeps a single coarse mutex (`g_config_mutex` in `config.h`).
 * Its contention is effectively zero (writes happen only in MAINTENANCE,
 * when sensor readers are paused), so per-section locking would add
 * complexity without a measurable benefit.
 */
#ifndef STATUS_H
#define STATUS_H

#include "FreeRTOS.h"
#include "config.h"
#include "reset.h"
#include "semphr.h"
#include "state_machine.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * @brief System status section.
 *
 * All fields in this section are atomic scalars and are accessed lock-free.
 */
typedef struct {
    volatile SystemState_t  state;             /**< Current system state (atomic) */
    volatile ResetReason_t  last_reset_reason; /**< Detected reset source at boot (atomic) */
    volatile ConfigSource_t config_source;     /**< Flash or default config indicator (atomic) */
    volatile uint32_t       uptime_s;          /**< Seconds since scheduler start (atomic) */
} StatusSystem_t;

/**
 * @brief BME280 status section.
 *
 * Writers take `g_status_bme280_mutex`. `sensor_ok` is `volatile` so it may
 * additionally be read lock-free where a coherent section snapshot is not
 * required (see SELFTEST in state_machine.c).
 */
typedef struct {
    volatile bool sensor_ok;          /**< true if last read succeeded (atomic; also covered by section mutex) */
    float         last_temp;          /**< Last temperature reading in deg C */
    float         last_humidity;      /**< Last humidity reading in %RH */
    float         last_pressure;      /**< Last pressure reading in hPa */
    uint8_t       threshold_exceeded; /**< Bitmask of exceeded thresholds (BME280_THRESH_*) */
} StatusBme280_t;

/**
 * @brief Gyroscope status section.
 *
 * Writers take `g_status_gyro_mutex`. `sensor_ok` is `volatile` for the same
 * reason as in `StatusBme280_t`.
 */
typedef struct {
    volatile bool sensor_ok;      /**< true if last read succeeded (atomic; also covered by section mutex) */
    bool          shock_detected; /**< true if any axis rate exceeds shock threshold */
    float         current_x_dps;  /**< Last X-axis angular rate in deg/s */
    float         current_y_dps;  /**< Last Y-axis angular rate in deg/s */
    float         current_z_dps;  /**< Last Z-axis angular rate in deg/s */
} StatusGyro_t;

/**
 * @brief Fan status section.
 *
 * Writers take `g_status_fan_mutex`.
 */
typedef struct {
    uint16_t current_rpm;        /**< Measured fan speed in RPM */
    uint8_t  current_duty_cycle; /**< Current PWM duty cycle (0–100 %) */
    bool     pid_active;         /**< true if PID control loop is running */
} StatusFan_t;

/**
 * @brief Flash status section.
 *
 * Writers take `g_status_flash_mutex`.
 */
typedef struct {
    uint32_t write_cycles;  /**< Total flash sector write cycles (wear counter) */
    bool     last_write_ok; /**< true if last flash write succeeded */
} StatusFlash_t;

/**
 * @brief Log status section.
 *
 * `entry_count` is a lock-free atomic scalar.
 */
typedef struct {
    volatile uint16_t entry_count; /**< Number of entries currently in the ring buffer (atomic) */
} StatusLog_t;

/**
 * @brief Complete system status.
 *
 * See @ref status_locking for the locking discipline.
 */
typedef struct {
    StatusSystem_t system; /**< System state and uptime (atomic scalars) */
    StatusBme280_t bme280; /**< BME280 sensor status (g_status_bme280_mutex) */
    StatusGyro_t   gyro;   /**< Gyroscope status (g_status_gyro_mutex) */
    StatusFan_t    fan;    /**< Fan control status (g_status_fan_mutex) */
    StatusFlash_t  flash;  /**< Flash persistence status (g_status_flash_mutex) */
    StatusLog_t    log;    /**< Log buffer status (atomic scalars) */
} Status_t;

/** Global status instance. */
extern Status_t g_status;

/** @name Per-section mutexes — see @ref status_locking */
/** @{ */
extern SemaphoreHandle_t g_status_bme280_mutex; /**< Protects `g_status.bme280.*` */
extern SemaphoreHandle_t g_status_gyro_mutex;   /**< Protects `g_status.gyro.*` */
extern SemaphoreHandle_t g_status_fan_mutex;    /**< Protects `g_status.fan.*` */
extern SemaphoreHandle_t g_status_flash_mutex;  /**< Protects `g_status.flash.*` */
/** @} */

/**
 * @brief Initialise status with safe defaults.
 *
 * @post g_status is zeroed, system.state = SYS_STATE_BOOT,
 *       system.config_source = CONFIG_FROM_DEFAULT.
 *
 * @note Section mutexes are created separately in `main()` after peripheral
 *       init and before the scheduler starts.
 */
void status_init(void);

#endif /* STATUS_H */

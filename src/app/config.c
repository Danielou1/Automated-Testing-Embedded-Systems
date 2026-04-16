/**
 * @file config.c
 * @brief Configuration — defaults, flash persistence, CRC32, and descriptor table.
 * @ingroup app
 *
 * Config is stored in flash sector 12 (bank 2, 0x08100000) as a
 * ConfigFlashBlock_t: magic + wear counter + Config_t + CRC32.
 */
#include "config.h"
#include "debug.h"
#include "flash.h"
#include "status.h"

#include <string.h>

Config_t          g_config;
SemaphoreHandle_t g_config_mutex;

/** @name Flash storage constants */
/** @{ */
#define CONFIG_FLASH_MAGIC 0x57534346U /**< "WSCF" — magic header */
#define CONFIG_FLASH_ADDR 0x08100000U  /**< Sector 12, bank 2 start address */
#define CONFIG_FLASH_SECTOR 12U        /**< Flash sector number */
/** @} */

/**
 * @brief On-flash layout for persistent configuration.
 */
typedef struct {
    uint32_t magic;        /**< Must equal CONFIG_FLASH_MAGIC */
    uint32_t wear_counter; /**< Incremented on each successful write */
    Config_t config;       /**< Raw config struct */
    uint32_t crc32;        /**< CRC32 over magic + wear_counter + config */
} ConfigFlashBlock_t;

/** Dirty flag — set when config is modified, cleared after flash write. */
static volatile bool config_dirty;

/* ---- CRC32 -------------------------------------------------------------- */

/**
 * @brief Compute CRC32 (ISO 3309 / zlib polynomial) over a byte buffer.
 *
 * @param data  Input data.
 * @param len   Length in bytes.
 *
 * @return CRC32 value.
 */
static uint32_t crc32_calc(const void *data, uint32_t len) {
    const uint8_t *p   = (const uint8_t *)data;
    uint32_t       crc = 0xFFFFFFFFU;

    for (uint32_t i = 0; i < len; i++) {
        crc ^= p[i];
        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 1U) {
                crc = (crc >> 1) ^ 0xEDB88320U;
            } else {
                crc >>= 1;
            }
        }
    }
    return ~crc;
}

/* ---- Descriptor table --------------------------------------------------- */

/**
 * @brief Config field descriptor — maps ConfigId_t to a field in g_config.
 */
typedef struct {
    ConfigId_t config_id;  /**< Config identifier */
    void      *field_ptr;  /**< Pointer to field in g_config */
    uint8_t    field_size; /**< Field size in bytes */
} ConfigDescriptor_t;

/** Config field lookup table. */
static const ConfigDescriptor_t config_table[] = {
    {CONFIG_ID_BME280_INTERVAL, &g_config.bme280.sample_interval_ms, sizeof(uint16_t)},
    {CONFIG_ID_BME280_TEMP_HIGH, &g_config.bme280.temp_threshold_high, sizeof(float)},
    {CONFIG_ID_BME280_HUM_HIGH, &g_config.bme280.humidity_threshold_high, sizeof(float)},
    {CONFIG_ID_BME280_PRES_LOW, &g_config.bme280.pressure_threshold_low, sizeof(float)},
    {CONFIG_ID_GYRO_INTERVAL, &g_config.gyro.sample_interval_ms, sizeof(uint16_t)},
    {CONFIG_ID_GYRO_SHOCK_THRESH, &g_config.gyro.shock_threshold_dps, sizeof(float)},
    {CONFIG_ID_FAN_TARGET_RPM, &g_config.fan.target_rpm, sizeof(uint16_t)},
    {CONFIG_ID_FAN_PID_KP, &g_config.fan.pid_kp, sizeof(float)},
    {CONFIG_ID_FAN_PID_KI, &g_config.fan.pid_ki, sizeof(float)},
    {CONFIG_ID_FAN_PID_KD, &g_config.fan.pid_kd, sizeof(float)},
    {CONFIG_ID_FAN_SAFE_DUTY, &g_config.fan.safe_state_duty_cycle, sizeof(uint8_t)},
    {CONFIG_ID_FLASH_LOG_INTERVAL, &g_config.flash.log_interval_s, sizeof(uint16_t)},
};

#define CONFIG_TABLE_SIZE (sizeof(config_table) / sizeof(config_table[0]))

/* ---- Public API --------------------------------------------------------- */

void config_init(void) {
    /* BME280 defaults */
    g_config.bme280.sample_interval_ms      = 5000;
    g_config.bme280.temp_threshold_high     = 40.0f;
    g_config.bme280.humidity_threshold_high = 80.0f;
    g_config.bme280.pressure_threshold_low  = 950.0f;

    /* Gyroscope defaults */
    g_config.gyro.sample_interval_ms  = 100;
    g_config.gyro.shock_threshold_dps = 200.0f;

    /* Fan defaults */
    g_config.fan.target_rpm            = 1500;
    g_config.fan.pid_kp                = 0.2f;
    g_config.fan.pid_ki                = 0.08f;
    g_config.fan.pid_kd                = 0.0f;
    g_config.fan.safe_state_duty_cycle = 50;

    /* Flash defaults */
    g_config.flash.log_interval_s = 300;
}

void config_load_from_flash(void) {
    const ConfigFlashBlock_t *block = (const ConfigFlashBlock_t *)CONFIG_FLASH_ADDR;

    if (block->magic != CONFIG_FLASH_MAGIC) {
        g_status.system.config_source = CONFIG_FROM_DEFAULT;
        debug_printf("[INIT] Config using defaults");
        return;
    }

    /* CRC covers magic + wear_counter + config */
    uint32_t expected = crc32_calc(block, offsetof(ConfigFlashBlock_t, crc32));
    if (expected != block->crc32) {
        g_status.system.config_source = CONFIG_FROM_DEFAULT;
        debug_printf("[INIT] Config using defaults");
        return;
    }

    memcpy(&g_config, &block->config, sizeof(Config_t));
    g_status.system.config_source = CONFIG_FROM_FLASH;
    g_status.flash.write_cycles   = block->wear_counter;
    debug_printf("[INIT] Config loaded from flash");
}

bool config_save_to_flash(void) {
    /* Read current wear counter from flash */
    const ConfigFlashBlock_t *old_block = (const ConfigFlashBlock_t *)CONFIG_FLASH_ADDR;
    uint32_t                  wear      = 0;
    if (old_block->magic == CONFIG_FLASH_MAGIC) {
        wear = old_block->wear_counter;
    }
    wear++;

    /* Snapshot g_config under mutex, then release before slow flash ops */
    ConfigFlashBlock_t block;
    block.magic        = CONFIG_FLASH_MAGIC;
    block.wear_counter = wear;
    xSemaphoreTake(g_config_mutex, portMAX_DELAY);
    memcpy(&block.config, &g_config, sizeof(Config_t));
    xSemaphoreGive(g_config_mutex);
    block.crc32 = crc32_calc(&block, offsetof(ConfigFlashBlock_t, crc32));

    /* Erase + write (slow, no mutex held) */
    bool ok =
        flash_driver.erase_sector(CONFIG_FLASH_SECTOR) && flash_driver.write(CONFIG_FLASH_ADDR, &block, sizeof(block));

    /* Flash section is a coherent group — take its mutex.
     * system.config_source is an atomic scalar — no lock needed. */
    xSemaphoreTake(g_status_flash_mutex, portMAX_DELAY);
    if (ok) {
        g_status.flash.write_cycles  = wear;
        g_status.flash.last_write_ok = true;
    } else {
        g_status.flash.last_write_ok = false;
    }
    xSemaphoreGive(g_status_flash_mutex);

    if (ok) {
        g_status.system.config_source = CONFIG_FROM_FLASH;
    }

    if (ok) {
        debug_printf("[CONFIG] saved to flash, wear=%lu", (unsigned long)wear);
    } else {
        debug_printf("[CONFIG] flash write FAILED");
    }
    return ok;
}

bool config_get_descriptor(ConfigId_t id, void **field_ptr, uint8_t *field_size) {
    for (uint32_t i = 0; i < CONFIG_TABLE_SIZE; i++) {
        if (config_table[i].config_id == id) {
            *field_ptr  = config_table[i].field_ptr;
            *field_size = config_table[i].field_size;
            return true;
        }
    }
    return false;
}

void config_set_dirty(void) { config_dirty = true; }

bool config_check_and_clear_dirty(void) {
    if (!config_dirty) {
        return false;
    }
    config_dirty = false;
    return true;
}

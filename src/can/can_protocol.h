/**
 * @file can_protocol.h
 * @brief CAN protocol definitions — frame IDs, sub-IDs, and authentication constants.
 * @ingroup can
 *
 * @defgroup can CAN Protocol
 * @brief CAN bus communication — frame definitions, TX broadcasts, and RX command handling.
 * @{
 */
#ifndef CAN_PROTOCOL_H
#define CAN_PROTOCOL_H

#include <stdint.h>

/** @name Broadcast frame IDs (SUT -> Host, cyclic) */
/** @{ */
#define CAN_ID_BROADCAST_BME280_TEMP 0x100U /**< BME280 temperature broadcast */
#define CAN_ID_BROADCAST_BME280_HUM 0x101U  /**< BME280 humidity broadcast */
#define CAN_ID_BROADCAST_BME280_PRES 0x102U /**< BME280 pressure broadcast */
#define CAN_ID_BROADCAST_GYRO_X 0x103U      /**< Gyro X-axis angular rate broadcast */
#define CAN_ID_BROADCAST_GYRO_Y 0x104U      /**< Gyro Y-axis angular rate broadcast */
#define CAN_ID_BROADCAST_GYRO_Z 0x105U      /**< Gyro Z-axis angular rate broadcast */
#define CAN_ID_BROADCAST_SAFE_STATE 0x106U  /**< One-shot SAFE_STATE entry broadcast (payload reserved, all zero) */
/** @} */

/** @name Command frame IDs (Host -> SUT) */
/** @{ */
#define CAN_ID_CMD_READ_STATUS 0x200U    /**< Query a status field */
#define CAN_ID_CMD_READ_CONFIG 0x201U    /**< Query a config parameter */
#define CAN_ID_CMD_WRITE_CONFIG 0x202U   /**< Write a config parameter (MAINTENANCE only) */
#define CAN_ID_CMD_ENTER_MAINT 0x203U    /**< Request maintenance mode authentication */
#define CAN_ID_CMD_AUTH_MAINT 0x204U     /**< Submit challenge response */
#define CAN_ID_CMD_EXIT_MAINT 0x205U     /**< Request exit from MAINTENANCE */
#define CAN_ID_CMD_ENTER_STANDBY 0x207U  /**< Request entry to STANDBY */
#define CAN_ID_CMD_GET_LOG_ENTRY 0x208U  /**< Retrieve a log entry by index */
#define CAN_ID_CMD_CLEAR_WATCHDOG 0x209U /**< Clear SAFE_STATE watchdog latch (SAFE → SELFTEST → ACTIVE) */
/** @} */

/** @name Response frame IDs (SUT -> Host) */
/** @{ */
#define CAN_ID_RESP_STATUS 0x300U      /**< Status query response */
#define CAN_ID_RESP_CONFIG 0x301U      /**< Config query response */
#define CAN_ID_RESP_AUTH_MAINT 0x302U  /**< Maintenance auth ACK/NACK */
#define CAN_ID_RESP_ENTER_MAINT 0x303U /**< Maintenance challenge (random uint32) */
#define CAN_ID_RESP_LOG_ENTRY 0x305U   /**< Log entry response */
/** @} */

/** @name Authentication constants */
/** @{ */
#define MAINTENANCE_SECRET 0xDEADBEEFU         /**< Shared secret for challenge XOR */
#define MAINTENANCE_CHALLENGE_TIMEOUT_MS 5000U /**< Challenge expiry in ms */
/** @} */

/* ---- Status sub-IDs (byte 0 of CMD_READ_STATUS / RESP_STATUS) ----------- */

/**
 * @brief Status identifier for CMD_READ_STATUS queries.
 */
typedef enum {
    STATUS_ID_SYSTEM_STATE = 0x00,      /**< Current SystemState_t */
    STATUS_ID_LAST_RESET_REASON = 0x02, /**< Last ResetReason_t */
    STATUS_ID_CONFIG_SOURCE = 0x03,     /**< ConfigSource_t */
    STATUS_ID_UPTIME = 0x04,            /**< System uptime in seconds */
    STATUS_ID_BME280 = 0x10,            /**< BME280 sensor status */
    STATUS_ID_GYRO = 0x20,              /**< Gyroscope status */
    STATUS_ID_FAN = 0x30,               /**< Fan status */
    STATUS_ID_FLASH = 0x50,             /**< Flash status */
    STATUS_ID_LOG = 0x60,               /**< Log entry count */
} StatusId_t;

/* ---- Config sub-IDs (byte 0 of CMD_READ_CONFIG / RESP_CONFIG) ----------- */

/**
 * @brief Config identifier for CMD_READ_CONFIG queries.
 */
typedef enum {
    CONFIG_ID_BME280_INTERVAL = 0x00,    /**< BME280 sample interval (ms) */
    CONFIG_ID_BME280_TEMP_HIGH = 0x01,   /**< BME280 temp threshold high */
    CONFIG_ID_BME280_HUM_HIGH = 0x02,    /**< BME280 humidity threshold high */
    CONFIG_ID_BME280_PRES_LOW = 0x03,    /**< BME280 pressure threshold low */
    CONFIG_ID_GYRO_INTERVAL = 0x10,      /**< Gyro sample interval (ms) */
    CONFIG_ID_GYRO_SHOCK_THRESH = 0x11,  /**< Gyro shock threshold (dps) */
    CONFIG_ID_FAN_TARGET_RPM = 0x20,     /**< Fan target RPM */
    CONFIG_ID_FAN_PID_KP = 0x21,         /**< Fan PID Kp */
    CONFIG_ID_FAN_PID_KI = 0x22,         /**< Fan PID Ki */
    CONFIG_ID_FAN_PID_KD = 0x23,         /**< Fan PID Kd */
    CONFIG_ID_FAN_SAFE_DUTY = 0x26,      /**< Fan safe-state duty cycle */
    CONFIG_ID_FLASH_LOG_INTERVAL = 0x30, /**< Flash log interval (s) */
} ConfigId_t;

#endif /* CAN_PROTOCOL_H */
/** @} */

/**
 * @file log.h
 * @brief Event logging — ring buffer for timestamped system events.
 * @ingroup app
 */
#ifndef LOG_H
#define LOG_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Log severity levels.
 */
typedef enum {
    LOG_LEVEL_DEBUG = 0, /**< Verbose debug output */
    LOG_LEVEL_INFO  = 1, /**< Normal operational events (state transitions, init) */
    LOG_LEVEL_WARN  = 2, /**< Abnormal but recoverable conditions */
    LOG_LEVEL_ERROR = 3, /**< Errors requiring attention (SAFE_STATE triggers) */
    LOG_LEVEL_FATAL = 4, /**< Unrecoverable errors (FAULT entry) */
} LogLevel_t;

/**
 * @brief Log source identifiers.
 */
typedef enum {
    LOG_SOURCE_SYSTEM = 0x00, /**< State machine and system-level events */
    LOG_SOURCE_BME280 = 0x01, /**< BME280 sensor events */
    LOG_SOURCE_GYRO   = 0x02, /**< Gyroscope events */
    LOG_SOURCE_FAN    = 0x03, /**< Fan control events */
    LOG_SOURCE_CAN    = 0x04, /**< CAN bus events */
    LOG_SOURCE_FLASH  = 0x05, /**< Flash storage events */
} LogSource_t;

/**
 * @brief A single log entry.
 */
typedef struct {
    uint32_t    timestamp_seq; /**< Monotonic sequence counter (not wall-clock time) */
    LogLevel_t  level;         /**< Severity level */
    LogSource_t source;        /**< Originating module */
    uint32_t    code;          /**< Module-specific event code */
} LogEntry_t;

/** @name Fan log codes (LOG_SOURCE_FAN) */
/** @{ */
#define LOG_CODE_FAN_PID_START 0x0010U /**< PID control loop (re)started on entry to ACTIVE */
/** @} */

/** @name System log codes (LOG_SOURCE_SYSTEM and per-sensor on SELFTEST fail) */
/** @{ */
#define LOG_CODE_SELFTEST_FAIL 0x0007U /**< Per-sensor FATAL entry when SELFTEST fails */
#define LOG_CODE_STANDBY_ENTRY 0x0008U /**< INFO entry on STANDBY entry */
/** @} */

/** @name SAFE_STATE log codes */
/** @{ */
#define LOG_CODE_SAFE_WATCHDOG_RESET 0x0021U /**< SAFE entry: previous reset was watchdog (ERROR) */
#define LOG_CODE_SAFE_RESOLVED 0x0023U       /**< SAFE exit: watchdog latch cleared (INFO) */
/** @} */

/** Maximum entries in the ring buffer. Oldest entry is overwritten when full. */
#define LOG_BUFFER_SIZE 64

/** Minimum level for a log entry to be recorded. */
#define LOG_LEVEL LOG_LEVEL_INFO

/**
 * @brief Initialise the log ring buffer.
 *
 * @post Buffer is zeroed, head/count/seq reset to 0.
 */
void log_init(void);

/**
 * @brief Write a log entry. Entries below LOG_LEVEL are discarded.
 *
 * @param level  Severity level.
 * @param source Originating module.
 * @param code   Event code.
 */
void log_write(LogLevel_t level, LogSource_t source, uint32_t code);

/**
 * @brief Retrieve a log entry by index. Index 0 = newest.
 *
 * @param index  Entry index (0 = newest).
 * @param out    Pointer to store the retrieved entry.
 * @retval true  Entry exists and was copied to @p out.
 * @retval false Index out of range or @p out is NULL.
 */
bool log_get_entry(uint16_t index, LogEntry_t *out);

/**
 * @brief Get the total number of entries currently stored.
 *
 * @return Entry count (0 to LOG_BUFFER_SIZE).
 */
uint16_t log_get_count(void);

#endif /* LOG_H */

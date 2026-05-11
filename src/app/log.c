/**
 * @file log.c
 * @brief Event log ring buffer implementation.
 * @ingroup app
 */
#include "log.h"

#include "status.h"

#include <string.h>

static LogEntry_t log_buffer[LOG_BUFFER_SIZE]; /**< Ring buffer storage for log entries. */
static uint16_t log_head = 0;                  /**< Next write position in ring buffer */
static uint16_t log_count = 0;                 /**< Current number of stored entries */
static uint32_t log_seq = 0;                   /**< Monotonic sequence counter */

void log_init(void) {
    memset(log_buffer, 0, sizeof(log_buffer));
    log_head = 0;
    log_count = 0;
    log_seq = 0;
}

void log_write(LogLevel_t level, LogSource_t source, uint32_t code) {
    if (level < LOG_LEVEL) {
        return;
    }

    LogEntry_t *entry = &log_buffer[log_head];
    entry->timestamp_seq = log_seq++;
    entry->level = level;
    entry->source = source;
    entry->code = code;

    log_head = (log_head + 1) % LOG_BUFFER_SIZE;
    if (log_count < LOG_BUFFER_SIZE) {
        log_count++;
    }

    /* entry_count is a volatile atomic scalar — no mutex needed.
     * See status.h @ref status_locking. */
    g_status.log.entry_count = log_count;
}

bool log_get_entry(uint16_t index, LogEntry_t *out) {
    if (index >= log_count || out == NULL) {
        return false;
    }

    /* Index 0 = newest entry. Head points to the next write slot,
     * so the newest entry is at (head - 1). */
    uint16_t pos = (log_head + LOG_BUFFER_SIZE - 1 - index) % LOG_BUFFER_SIZE;
    *out = log_buffer[pos];
    return true;
}

uint16_t log_get_count(void) { return log_count; }

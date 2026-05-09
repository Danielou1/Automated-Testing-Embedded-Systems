/**
 * @file debug.h
 * @brief UART debug output — printf-style logging over UART1.
 * @ingroup core
 *
 * @defgroup core Core Infrastructure
 * @brief Cross-cutting platform infrastructure shared by all layers.
 * @{
 */
#ifndef CORE_DEBUG_H
#define CORE_DEBUG_H

#include <stdint.h>

/**
 * @brief Initialise UART1 debug output (PA9/PA10, 115200 8N1).
 *
 * @warning Must be called before any debug_printf() usage.
 */
void debug_init(void);

/**
 * @brief Transmit a buffer over UART1 (debug port).
 *
 * @warning Uses HAL_UART_Transmit with HAL_MAX_DELAY — must not be called
 *          from ISR context.
 *
 * @param buf  Pointer to data buffer.
 * @param len  Number of bytes to transmit.
 */
void debug_uart_send(const char *buf, uint16_t len);

#ifdef UART_LOGGING_ENABLED
#include <stdio.h>
/**
 * @brief Printf-style debug output over UART. No-op when UART_LOGGING_ENABLED is not defined.
 *
 * Formats into a 128-byte stack buffer, appends \\r\\n, and transmits via
 * debug_uart_send(). Output is truncated if it exceeds the buffer.
 */
#define debug_printf(fmt, ...)                                                                                         \
    do {                                                                                                               \
        char _dbg_buf[128];                                                                                            \
        int _dbg_n = snprintf(_dbg_buf, sizeof(_dbg_buf), fmt "\r\n", ##__VA_ARGS__);                                  \
        if (_dbg_n > 0) {                                                                                              \
            debug_uart_send(_dbg_buf, (uint16_t) _dbg_n);                                                              \
        }                                                                                                              \
    } while (0)
#else
/** @brief No-op fallback when UART_LOGGING_ENABLED is undefined (release builds). */
#define debug_printf(fmt, ...) ((void) 0)
#endif

#endif /* CORE_DEBUG_H */
/** @} */

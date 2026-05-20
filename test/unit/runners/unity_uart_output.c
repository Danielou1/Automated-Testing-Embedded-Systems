#include "debug.h"
#include "unity_config.h"

#include <stdbool.h>
#include <stddef.h>

static bool previous_char_was_cr;

/**
 * @brief Outputs a single character via UART.
 * @param c The character to output.
 */
void unity_uart_output_char(int c)
{
    const char ch = (char)c;

    if (ch == '\n' && !previous_char_was_cr) {
        const char cr = '\r';
        debug_uart_send(&cr, 1);
    }

    debug_uart_send(&ch, 1);
    previous_char_was_cr = (ch == '\r');
}

/**
 * @brief Outputs a string via UART.
 * @param text The string to output.
 */
void unity_uart_output_string(const char *text)
{
    if (text == NULL) {
        return;
    }

    while (*text != '\0') {
        unity_uart_output_char((unsigned char)*text);
        text++;
    }
}

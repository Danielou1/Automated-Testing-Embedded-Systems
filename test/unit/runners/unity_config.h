#ifndef UNITY_CONFIG_H
#define UNITY_CONFIG_H

#include "debug.h"

void unity_uart_output_char(int c);
void unity_uart_output_string(const char *text);

// Unity configuration macros
// Redirect Unity's output functions to our UART output functions for 
// character and string output, and define flush, start, and complete functions as needed.
#define UNITY_OUTPUT_CHAR(a) unity_uart_output_char(a)

#define UNITY_OUTPUT_FLUSH() \
    do {                     \
    } while (0)

#define UNITY_OUTPUT_START() unity_uart_output_string("\r\n[UNITY] begin\r\n")

#define UNITY_OUTPUT_COMPLETE() unity_uart_output_string("[UNITY] end\r\n")
#endif

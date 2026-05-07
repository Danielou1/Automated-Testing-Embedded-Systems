#ifndef UNITY_CONFIG_H
#define UNITY_CONFIG_H

#include "debug.h"

void unity_uart_output_char(int c);

#define UNITY_OUTPUT_CHAR(a) unity_uart_output_char(a)


#define UNITY_OUTPUT_START() \
    debug_uart_send("\r\n<<<UNITY_BEGIN>>>\r\n", 30)

#define UNITY_OUTPUT_COMPLETE() \
    debug_uart_send("\r\n<<<UNITY_END>>>\r\n", 25)
#endif
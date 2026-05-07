#include "debug.h"
#include "unity_config.h"

void unity_uart_output_char(int c)
{
    char ch = (char)c;
    debug_uart_send(&ch, 1);
}
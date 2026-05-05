#ifndef UNITY_CONFIG_H
#define UNITY_CONFIG_H

void unity_uart_output_char(int c);

#define UNITY_OUTPUT_CHAR(a) unity_uart_output_char(a)

#endif
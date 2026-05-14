#ifndef HAL_UART_MOCK_H
#define HAL_UART_MOCK_H

#include <stdint.h>

#include "stm32f4xx_hal.h"

const UART_HandleTypeDef *hal_uart_mock_last_init(void);
const UART_HandleTypeDef *hal_uart_mock_last_transmit_handle(void);
const uint8_t *hal_uart_mock_last_transmit_data(void);
uint16_t hal_uart_mock_last_transmit_len(void);
uint32_t hal_uart_mock_last_transmit_timeout(void);

#endif

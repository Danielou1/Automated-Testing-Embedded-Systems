#ifndef HAL_WRAP_MOCK_H
#define HAL_WRAP_MOCK_H

#include <stdbool.h>
#include <stdint.h>

#include "stm32f4xx_hal.h"

void hal_mock_reset(void);
void hal_mock_enable(void);
void hal_mock_disable(void);
bool hal_mock_is_enabled(void);

const UART_HandleTypeDef *hal_mock_last_uart_init(void);
const UART_HandleTypeDef *hal_mock_last_uart_transmit_handle(void);
const uint8_t *hal_mock_last_uart_transmit_data(void);
uint16_t hal_mock_last_uart_transmit_len(void);
uint32_t hal_mock_last_uart_transmit_timeout(void);

GPIO_TypeDef *hal_mock_last_gpio_port(void);
const GPIO_InitTypeDef *hal_mock_last_gpio_init(void);

#endif

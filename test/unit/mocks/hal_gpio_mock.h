#ifndef HAL_GPIO_MOCK_H
#define HAL_GPIO_MOCK_H

#include "stm32f4xx_hal.h"

GPIO_TypeDef *hal_gpio_mock_last_port(void);
const GPIO_InitTypeDef *hal_gpio_mock_last_init(void);

#endif

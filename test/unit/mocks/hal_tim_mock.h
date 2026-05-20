#ifndef HAL_TIM_MOCK_H
#define HAL_TIM_MOCK_H

#include <stdint.h>
#include "stm32f4xx_hal.h"

void hal_tim_mock_set_tick(uint32_t tick);
void hal_tim_mock_set_captured_value(uint32_t value);
uint32_t hal_tim_mock_get_last_pwm_pulse(void);

#endif

#include "hal_tim_mock.h"
#include "hw_mock.h"
#include "hw_mock_private.h"
#include <string.h>

TIM_TypeDef mock_tim2;
TIM_TypeDef mock_tim3;

static uint32_t mock_tick = 0;
static uint32_t mock_captured_value = 0;
static uint32_t last_pwm_pulse = 0;

void hal_tim_mock_reset(void)
{
    mock_tick = 0;
    mock_captured_value = 0;
    last_pwm_pulse = 0;
}

void hal_tim_mock_set_tick(uint32_t tick)
{
    mock_tick = tick;
}

void hal_tim_mock_set_captured_value(uint32_t value)
{
    mock_captured_value = value;
}

uint32_t hal_tim_mock_get_last_pwm_pulse(void)
{
    return last_pwm_pulse;
}

void hal_tim_mock_set_compare(TIM_HandleTypeDef *htim, uint32_t channel, uint32_t compare)
{
    (void)htim;
    (void)channel;
    last_pwm_pulse = compare;
}

HAL_StatusTypeDef HAL_TIM_PWM_Init(TIM_HandleTypeDef *htim) { (void)htim; return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *htim, TIM_OC_InitTypeDef *sConfig, uint32_t Channel)
{
    (void)htim;
    (void)sConfig;
    (void)Channel;
    return HAL_OK;
}
HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t Channel) { (void)htim; (void)Channel; return HAL_OK; }

HAL_StatusTypeDef HAL_TIM_IC_Init(TIM_HandleTypeDef *htim) { (void)htim; return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_IC_ConfigChannel(TIM_HandleTypeDef *htim, TIM_IC_InitTypeDef *sConfig, uint32_t Channel)
{
    (void)htim;
    (void)sConfig;
    (void)Channel;
    return HAL_OK;
}
HAL_StatusTypeDef HAL_TIM_IC_Start_IT(TIM_HandleTypeDef *htim, uint32_t Channel) { (void)htim; (void)Channel; return HAL_OK; }

void HAL_TIM_IRQHandler(TIM_HandleTypeDef *htim) { (void)htim; }
uint32_t HAL_TIM_ReadCapturedValue(TIM_HandleTypeDef *htim, uint32_t Channel)
{
    (void)htim;
    (void)Channel;
    return mock_captured_value;
}

uint32_t HAL_GetTick(void) { return mock_tick; }

void HAL_NVIC_SetPriority(int IRQn, uint32_t PreemptPriority, uint32_t SubPriority) { (void)IRQn; (void)PreemptPriority; (void)SubPriority; }
void HAL_NVIC_EnableIRQ(int IRQn) { (void)IRQn; }

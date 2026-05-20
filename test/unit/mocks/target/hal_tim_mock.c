#include "hal_tim_mock.h"
#include "hw_mock.h"
#include "hw_mock_private.h"
#include <string.h>

/* Fake registers to catch macro writes on target */
static TIM_TypeDef fake_tim2_regs;
static TIM_TypeDef fake_tim3_regs;

static uint32_t mock_tick = 0;
static uint32_t mock_captured_value = 0;

void hal_tim_mock_reset(void)
{
    mock_tick = 0;
    mock_captured_value = 0;
    memset(&fake_tim2_regs, 0, sizeof(fake_tim2_regs));
    memset(&fake_tim3_regs, 0, sizeof(fake_tim3_regs));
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
    /* On target, the __HAL_TIM_SET_COMPARE macro writes directly to CCR1 (for Channel 1) */
    return (uint32_t)fake_tim3_regs.CCR1;
}

/* Real function prototypes for wrapping */
HAL_StatusTypeDef __real_HAL_TIM_PWM_Init(TIM_HandleTypeDef *htim);
HAL_StatusTypeDef __real_HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *htim, TIM_OC_InitTypeDef *sConfig, uint32_t Channel);
HAL_StatusTypeDef __real_HAL_TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t Channel);
HAL_StatusTypeDef __real_HAL_TIM_IC_Init(TIM_HandleTypeDef *htim);
HAL_StatusTypeDef __real_HAL_TIM_IC_ConfigChannel(TIM_HandleTypeDef *htim, TIM_IC_InitTypeDef *sConfig, uint32_t Channel);
HAL_StatusTypeDef __real_HAL_TIM_IC_Start_IT(TIM_HandleTypeDef *htim, uint32_t Channel);
uint32_t __real_HAL_TIM_ReadCapturedValue(TIM_HandleTypeDef *htim, uint32_t Channel);
void __real_HAL_TIM_IRQHandler(TIM_HandleTypeDef *htim);
uint32_t __real_HAL_GetTick(void);

/* Wraps */
HAL_StatusTypeDef __wrap_HAL_TIM_PWM_Init(TIM_HandleTypeDef *htim)
{
    if (hw_mock_is_enabled()) {
        /* Redirect hardware instance to fake registers to catch macro writes */
        if (htim->Instance == TIM3) {
            htim->Instance = &fake_tim3_regs;
        }
        return HAL_OK;
    }
    return __real_HAL_TIM_PWM_Init(htim);
}

HAL_StatusTypeDef __wrap_HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *htim, TIM_OC_InitTypeDef *sConfig, uint32_t Channel)
{
    if (hw_mock_is_enabled()) return HAL_OK;
    return __real_HAL_TIM_PWM_ConfigChannel(htim, sConfig, Channel);
}

HAL_StatusTypeDef __wrap_HAL_TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t Channel)
{
    if (hw_mock_is_enabled()) return HAL_OK;
    return __real_HAL_TIM_PWM_Start(htim, Channel);
}

HAL_StatusTypeDef __wrap_HAL_TIM_IC_Init(TIM_HandleTypeDef *htim)
{
    if (hw_mock_is_enabled()) {
        if (htim->Instance == TIM2) {
            htim->Instance = &fake_tim2_regs;
        }
        return HAL_OK;
    }
    return __real_HAL_TIM_IC_Init(htim);
}

HAL_StatusTypeDef __wrap_HAL_TIM_IC_ConfigChannel(TIM_HandleTypeDef *htim, TIM_IC_InitTypeDef *sConfig, uint32_t Channel)
{
    if (hw_mock_is_enabled()) return HAL_OK;
    return __real_HAL_TIM_IC_ConfigChannel(htim, sConfig, Channel);
}

HAL_StatusTypeDef __wrap_HAL_TIM_IC_Start_IT(TIM_HandleTypeDef *htim, uint32_t Channel)
{
    if (hw_mock_is_enabled()) return HAL_OK;
    return __real_HAL_TIM_IC_Start_IT(htim, Channel);
}

uint32_t __wrap_HAL_TIM_ReadCapturedValue(TIM_HandleTypeDef *htim, uint32_t Channel)
{
    if (hw_mock_is_enabled()) return mock_captured_value;
    return __real_HAL_TIM_ReadCapturedValue(htim, Channel);
}

void __wrap_HAL_TIM_IRQHandler(TIM_HandleTypeDef *htim)
{
    if (hw_mock_is_enabled()) return;
    __real_HAL_TIM_IRQHandler(htim);
}

uint32_t __wrap_HAL_GetTick(void)
{
    if (hw_mock_is_enabled()) return mock_tick;
    return __real_HAL_GetTick();
}

/* Internal driver call used via macro (only on host, kept for compatibility) */
void hal_tim_mock_set_compare(TIM_HandleTypeDef *htim, uint32_t channel, uint32_t compare)
{
    (void)htim;
    (void)channel;
    fake_tim3_regs.CCR1 = compare;
}

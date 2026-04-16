/**
 * @file fan.c
 * @brief Fan driver — TIM3_CH1 PWM on PB4 (open-drain, 25 kHz) and TIM2_CH1 input capture on PA5.
 * @ingroup drivers
 *
 * PWM output uses TIM3_CH1 mapped to PB4 (AF2). Open-drain output relies on the
 * fan's internal 5 V pull-up to set the high level (Intel/Noctua 4-wire spec).
 *
 * Tacho measurement uses TIM2_CH1 (32-bit timer) configured as input capture
 * on rising edges at a 1 µs timebase. The ISR records the delta between
 * consecutive captures; one shaft revolution produces two tacho pulses, so
 * RPM = 60 × 10^6 / (2 × delta_us) = 30_000_000 / delta_us.
 */
#include "fan.h"

#include "debug.h"
#include "stm32f4xx_hal.h"

#include <math.h>

/* ---- Hardware constants ------------------------------------------------- */

/** PWM PSC/ARR: APB1 timer clock 90 MHz / (PSC+1=3) = 30 MHz tick; ARR=1199 → 25 kHz. */
#define FAN_PWM_PSC 2U
#define FAN_PWM_ARR 1199U

/** Tacho PSC: APB1 timer clock 90 MHz / (PSC+1=90) = 1 MHz tick (1 µs/tick). */
#define FAN_TACHO_PSC 89U

/** Tacho pulses per revolution (Noctua/Intel 4-wire spec). */
#define FAN_TACHO_PULSES_PER_REV 2U

/** If no tacho edge arrives within this window, reported RPM is 0. */
#define FAN_RPM_STALE_US 500000U

/** Minimum plausible edge-to-edge delta. Noctua rates the fan at ≤ 5000 RPM;
 *  with 2 pulses/rev that is 6000 µs per pulse. Shorter deltas are ringing /
 *  crosstalk glitches and must not perturb the PID. */
#define FAN_TACHO_MIN_DELTA_US 6000U

/* ---- HAL handles -------------------------------------------------------- */

static TIM_HandleTypeDef htim3_pwm;
static TIM_HandleTypeDef htim2_tacho;

/* ---- Tacho capture state (shared with ISR) ------------------------------ */

static volatile uint32_t tacho_last_capture_us;
static volatile uint32_t tacho_delta_us;
static volatile bool     tacho_have_edge;
static volatile uint32_t tacho_last_edge_tick;

/* ---- Internal helpers --------------------------------------------------- */

static bool pwm_init(void) {
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_TIM3_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin              = GPIO_PIN_4;
    gpio.Mode             = GPIO_MODE_AF_OD;
    gpio.Pull             = GPIO_NOPULL;
    gpio.Speed            = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate        = GPIO_AF2_TIM3;
    HAL_GPIO_Init(GPIOB, &gpio);

    htim3_pwm.Instance               = TIM3;
    htim3_pwm.Init.Prescaler         = FAN_PWM_PSC;
    htim3_pwm.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim3_pwm.Init.Period            = FAN_PWM_ARR;
    htim3_pwm.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim3_pwm.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_PWM_Init(&htim3_pwm) != HAL_OK) {
        return false;
    }

    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode             = TIM_OCMODE_PWM1;
    oc.Pulse              = 0;
    oc.OCPolarity         = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode         = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&htim3_pwm, &oc, TIM_CHANNEL_1) != HAL_OK) {
        return false;
    }

    return HAL_TIM_PWM_Start(&htim3_pwm, TIM_CHANNEL_1) == HAL_OK;
}

static bool tacho_init(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin              = GPIO_PIN_5;
    gpio.Mode             = GPIO_MODE_AF_PP;
    gpio.Pull             = GPIO_PULLUP;
    gpio.Speed            = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate        = GPIO_AF1_TIM2;
    HAL_GPIO_Init(GPIOA, &gpio);

    htim2_tacho.Instance               = TIM2;
    htim2_tacho.Init.Prescaler         = FAN_TACHO_PSC;
    htim2_tacho.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim2_tacho.Init.Period            = 0xFFFFFFFFU;
    htim2_tacho.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim2_tacho.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_IC_Init(&htim2_tacho) != HAL_OK) {
        return false;
    }

    TIM_IC_InitTypeDef ic = {0};
    ic.ICPolarity         = TIM_ICPOLARITY_RISING;
    ic.ICSelection        = TIM_ICSELECTION_DIRECTTI;
    ic.ICPrescaler        = TIM_ICPSC_DIV1;
    ic.ICFilter           = 0x0F;
    if (HAL_TIM_IC_ConfigChannel(&htim2_tacho, &ic, TIM_CHANNEL_1) != HAL_OK) {
        return false;
    }

    HAL_NVIC_SetPriority(TIM2_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    return HAL_TIM_IC_Start_IT(&htim2_tacho, TIM_CHANNEL_1) == HAL_OK;
}

/* ---- Interface implementations ----------------------------------------- */

static bool fan_driver_init(void) {
    tacho_last_capture_us = 0;
    tacho_delta_us        = 0;
    tacho_have_edge       = false;
    tacho_last_edge_tick  = 0;

    if (!pwm_init()) {
        return false;
    }
    return tacho_init();
}

static void fan_set_duty(float pct) {
    if (pct < 0.0f) {
        pct = 0.0f;
    }
    if (pct > 100.0f) {
        pct = 100.0f;
    }
    /* Scale against the full ARR to preserve all 1200 PWM steps; the PID's
     * percent output carries sub-percent resolution that we want to honour. */
    uint32_t pulse = (uint32_t)lroundf(pct * ((float)(FAN_PWM_ARR + 1U) / 100.0f));
    if (pulse > FAN_PWM_ARR + 1U) {
        pulse = FAN_PWM_ARR + 1U;
    }
    __HAL_TIM_SET_COMPARE(&htim3_pwm, TIM_CHANNEL_1, pulse);
}

static uint16_t fan_get_rpm(void) {
    if (!tacho_have_edge) {
        return 0U;
    }

    /* Age out stale readings: if last edge is older than FAN_RPM_STALE_US,
     * report zero so the caller sees the fan has stopped spinning. */
    uint32_t elapsed = HAL_GetTick() - tacho_last_edge_tick;
    if (elapsed > (FAN_RPM_STALE_US / 1000U)) {
        return 0U;
    }

    uint32_t delta = tacho_delta_us;
    if (delta == 0U) {
        return 0U;
    }

    /* RPM = 60 × 10^6 / (pulses_per_rev × delta_us) */
    uint32_t rpm = 60000000U / (FAN_TACHO_PULSES_PER_REV * delta);
    if (rpm > 0xFFFFU) {
        rpm = 0xFFFFU;
    }
    return (uint16_t)rpm;
}

static void fan_reset_tacho(void) {
    tacho_have_edge      = false;
    tacho_delta_us       = 0;
    tacho_last_edge_tick = HAL_GetTick();
}

FanInterface_t fan = {
    .init        = fan_driver_init,
    .set_duty    = fan_set_duty,
    .get_rpm     = fan_get_rpm,
    .reset_tacho = fan_reset_tacho,
};

/* ---- ISR forwarder + HAL callback -------------------------------------- */

void fan_tim2_irq_handler(void) { HAL_TIM_IRQHandler(&htim2_tacho); }

/**
 * @brief HAL callback on input capture — records edge delta in microseconds.
 */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance != TIM2) {
        return;
    }
    if (htim->Channel != HAL_TIM_ACTIVE_CHANNEL_1) {
        return;
    }

    uint32_t capture = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
    if (tacho_have_edge) {
        uint32_t delta = capture - tacho_last_capture_us;
        if (delta < FAN_TACHO_MIN_DELTA_US) {
            /* Glitch: ignore this edge entirely — keep prior anchor so the
             * next real edge produces a correct delta. */
            return;
        }
        tacho_delta_us = delta;
    }
    tacho_last_capture_us = capture;
    tacho_have_edge       = true;
    tacho_last_edge_tick  = HAL_GetTick();
}

/**
 * @file fan.h
 * @brief Fan driver interface — PWM output on TIM3_CH1 (PB4), tacho input capture on TIM2_CH2 (PA1).
 * @ingroup drivers
 *
 * Provides open-drain PWM drive at 25 kHz for a 4-wire Noctua 5 V fan and
 * period-based RPM measurement from the tacho line. The PID control loop lives
 * in `task_fan` (main.c) and uses the generic `Pid_t` from `core/pid.h`.
 */
#ifndef FAN_H
#define FAN_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Fan driver interface (function-pointer struct for testability).
 */
typedef struct {
    bool (*init)(void);          /**< Configure TIM3 PWM + TIM2 input capture */
    void (*set_duty)(float pct); /**< Set PWM duty cycle, 0.0–100.0 % (sub-percent values honoured) */
    uint16_t (*get_rpm)(void);   /**< Current shaft RPM (0 if no recent edge) */
    void (*reset_tacho)(void);   /**< Clear edge history — call on PID start */
} FanInterface_t;

/** Real fan driver instance. */
extern FanInterface_t fan;

/**
 * @brief Forward the TIM2 ISR into the HAL handler.
 *
 * Called from main.c's TIM2_IRQHandler. Exposed so main.c doesn't need to know
 * the TIM2 HAL handle.
 */
void fan_tim2_irq_handler(void);

#endif /* FAN_H */

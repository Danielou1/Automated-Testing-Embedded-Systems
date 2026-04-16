/**
 * @file pid.h
 * @brief Generic discrete PID controller.
 * @ingroup core
 *
 * Reusable control-loop module, MCU-agnostic. Uses
 * derivative-on-measurement (avoids setpoint-change kicks) and
 * conditional-integration anti-windup (integral does not accumulate when the
 * output is saturated and the error would push it further into saturation).
 */
#ifndef PID_H
#define PID_H

#include <stdbool.h>

/**
 * @brief PID controller state.
 */
typedef struct {
    float kp;               /**< Proportional gain */
    float ki;               /**< Integral gain (per second) */
    float kd;               /**< Derivative gain (per second) */
    float out_min;          /**< Output saturation lower bound */
    float out_max;          /**< Output saturation upper bound */
    float integral;         /**< Accumulated integral term */
    float prev_measurement; /**< Previous measurement for derivative */
    bool  have_prev;        /**< Guards first-call derivative kick */
} Pid_t;

/**
 * @brief Initialise a PID controller (clears state, sets gains/limits).
 *
 * @param p        Controller to initialise.
 * @param kp       Proportional gain.
 * @param ki       Integral gain (per second).
 * @param kd       Derivative gain (per second).
 * @param out_min  Output saturation lower bound.
 * @param out_max  Output saturation upper bound.
 */
void pid_init(Pid_t *p, float kp, float ki, float kd, float out_min, float out_max);

/**
 * @brief Reset accumulated state. Call on control-loop (re)start.
 *
 * @param p  Controller.
 */
void pid_reset(Pid_t *p);

/**
 * @brief Compute the next control output.
 *
 * @param p            Controller.
 * @param setpoint     Desired value.
 * @param measurement  Current measured value.
 * @param dt_s         Time since previous update, seconds.
 *
 * @return Saturated control output in [out_min, out_max].
 */
float pid_update(Pid_t *p, float setpoint, float measurement, float dt_s);

#endif /* PID_H */

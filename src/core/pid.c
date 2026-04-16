/**
 * @file pid.c
 * @brief Generic discrete PID controller implementation.
 * @ingroup core
 */
#include "pid.h"

void pid_init(Pid_t *p, float kp, float ki, float kd, float out_min, float out_max) {
    p->kp      = kp;
    p->ki      = ki;
    p->kd      = kd;
    p->out_min = out_min;
    p->out_max = out_max;
    pid_reset(p);
}

void pid_reset(Pid_t *p) {
    p->integral         = 0.0f;
    p->prev_measurement = 0.0f;
    p->have_prev        = false;
}

float pid_update(Pid_t *p, float setpoint, float measurement, float dt_s) {
    float error = setpoint - measurement;

    /* Derivative on measurement — avoids setpoint-change kicks */
    float d_term = 0.0f;
    if (p->have_prev && dt_s > 0.0f) {
        d_term = -p->kd * (measurement - p->prev_measurement) / dt_s;
    }
    p->prev_measurement = measurement;
    p->have_prev        = true;

    float p_term = p->kp * error;

    /* Tentative output without updating integral */
    float tentative = p_term + p->integral + d_term;

    /* Conditional integration: only accumulate if output is not saturated in
     * the direction the error would push it. */
    bool saturated_high = (tentative >= p->out_max) && (error > 0.0f);
    bool saturated_low  = (tentative <= p->out_min) && (error < 0.0f);
    if (!saturated_high && !saturated_low) {
        p->integral += p->ki * error * dt_s;
    }

    float output = p_term + p->integral + d_term;
    if (output > p->out_max) {
        output = p->out_max;
    } else if (output < p->out_min) {
        output = p->out_min;
    }
    return output;
}

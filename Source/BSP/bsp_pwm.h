#ifndef BSP_PWM_H
#define BSP_PWM_H

#include <stdbool.h>

/* Loads the safe start compare values and leaves the power outputs disabled. */
void bsp_pwm_init(void);

/* Enables CH1..CH3 together. CH4 stays an internal ADC trigger only. */
void bsp_pwm_start(void);

/* Stops CH1..CH3; safe to call more than once. */
void bsp_pwm_stop(void);

/*
 * duty is the desired high-side pulse fraction, 0..1.
 * TIM8 uses PWM mode 2, so CCR = ARR * (1 - duty).
 * The value written here takes effect at the next compare preload update.
 */
void bsp_pwm_set_duty(float duty_a, float duty_b, float duty_c);

bool bsp_pwm_is_started(void);

#endif /* BSP_PWM_H */

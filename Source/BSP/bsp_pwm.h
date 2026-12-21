#ifndef BSP_PWM_H
#define BSP_PWM_H

#include <stdbool.h>

/* 装入安全的初始比较值，功率输出仍保持关闭。 */
void bsp_pwm_init(void);

/* 同时使能 CH1～CH3 输出；CH4 只保留为内部 ADC 触发源。 */
void bsp_pwm_start(void);

/* 停止 CH1～CH3 输出；可以重复调用。 */
void bsp_pwm_stop(void);

/*
 * duty 是期望的高电平占空比，范围 0～1。
 * TIM8 使用 PWM mode 2，因此 CCR = ARR * (1 - duty)。
 * 写入值在下一个比较预装载更新事件统一生效。
 */
void bsp_pwm_set_duty(float duty_a, float duty_b, float duty_c);

bool bsp_pwm_is_started(void);

#endif

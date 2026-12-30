#ifndef CURR_LOOP_H
#define CURR_LOOP_H

#include <stdint.h>

void curr_loop_init(void);
void curr_loop_start_current(float iq_ref_a);
void curr_loop_start_speed(float speed_ref_m_rad_s);
uint8_t curr_loop_get_fault_flags(void);
void curr_loop_set_encoder_zero_raw(uint32_t zero_raw);
/* 调试采样链时用这些全局变量在调试器 Watch 窗口观察原始值。 */
extern volatile uint32_t g_loop_isr_count;
extern volatile uint16_t g_adc_ia_raw;
extern volatile uint16_t g_adc_ib_raw;
extern volatile uint16_t g_adc_ic_raw;
extern volatile uint16_t g_adc_vbus_raw;
extern volatile float g_ia_a;
extern volatile float g_ib_a;
extern volatile float g_ic_a;
extern volatile float g_vbus_v;
extern volatile float g_theta_m_rad;
extern volatile float g_theta_e_rad;
extern volatile uint32_t g_cordic_err_count;
extern volatile uint32_t g_encoder_zero_raw;
extern volatile uint32_t g_encoder_raw;
extern volatile uint8_t g_encoder_ok;
extern volatile uint8_t g_encoder_weak_field;
extern volatile float g_speed_e_rad_s;
extern volatile float g_speed_m_rad_s;
extern volatile float g_speed_rpm;

#endif

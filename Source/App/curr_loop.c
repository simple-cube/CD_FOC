#include "App/curr_loop.h"

#include "BSP/bsp_adc.h"
#include "BSP/bsp_enc_abz.h"
#include "Drivers/afe.h"
#include "Drivers/enc_abz.h"

volatile uint32_t g_loop_isr_count = 0U;
volatile uint16_t g_adc_ia_raw = 0U;
volatile uint16_t g_adc_ib_raw = 0U;
volatile uint16_t g_adc_ic_raw = 0U;
volatile uint16_t g_adc_vbus_raw = 0U;
volatile uint16_t g_enc_raw = 0U;
volatile float g_ia_a = 0.0f;
volatile float g_ib_a = 0.0f;
volatile float g_ic_a = 0.0f;
volatile float g_vbus_v = 0.0f;
volatile float g_theta_m_rad = 0.0f;
volatile float g_theta_e_rad = 0.0f;

static void curr_loop_isr(void);

void curr_loop_init(void)
{
    bsp_adc_set_callback(curr_loop_isr);
    g_loop_isr_count = 0U;
    g_adc_ia_raw = 0U;
    g_adc_ib_raw = 0U;
    g_adc_ic_raw = 0U;
    g_adc_vbus_raw = 0U;
    g_enc_raw = 0U;
    g_ia_a = 0.0f;
    g_ib_a = 0.0f;
    g_ic_a = 0.0f;
    g_vbus_v = 0.0f;
    g_theta_m_rad = 0.0f;
    g_theta_e_rad = 0.0f;
}

/*
 * 由 BSP 的 ADC 适配函数在注入序列转换完成后调用。
 * 当前阶段只保存原始码值，后续再把 FOC 加在这里。
 */
static void curr_loop_isr(void)
{
    bsp_adc_raw_t raw;
    uint16_t enc_raw;
    float i_abc[3];
    float vbus;
    float theta_m_rad;
    float theta_e_rad;

    bsp_adc_read_injected(&raw);
    afe_calib_feed(&raw);
    afe_convert(&raw, i_abc, &vbus);

    g_adc_ia_raw = raw.ia_raw;
    g_adc_ib_raw = raw.ib_raw;
    g_adc_ic_raw = raw.ic_raw;
    g_adc_vbus_raw = raw.vbus_raw;
    g_ia_a = i_abc[0];
    g_ib_a = i_abc[1];
    g_ic_a = i_abc[2];
    g_vbus_v = vbus;
    enc_raw = bsp_enc_abz_read();
    enc_abz_decode(enc_raw, &theta_m_rad, &theta_e_rad);
    g_enc_raw = enc_raw;
    g_theta_m_rad = theta_m_rad;
    g_theta_e_rad = theta_e_rad;
    g_loop_isr_count++;
}

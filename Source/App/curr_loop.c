#include "App/curr_loop.h"
#include "BSP/bsp_cordic.h"
#include "BSP/bsp_adc.h"
#include "BSP/bsp_enc_abz.h"
#include "Drivers/afe.h"
#include "Drivers/enc_abz.h"

#include "MotorCtrl/foc/foc_svpwm.h"
#include "MotorCtrl/foc/foc_math.h"
#include "Config/app_cfg.h"
#include "BSP/bsp_pwm.h"
#include "Drivers/enc_vce2755.h"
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
volatile uint32_t g_cordic_err_count = 0U;

volatile uint32_t g_vce_raw18 = 0;
volatile float    g_vce_theta_m_rad = 0;
volatile float    g_vce_theta_e_rad = 0;
volatile uint8_t  g_vce_spi_ok = 0;
volatile uint8_t  g_vce_smf = 0;
enc_vce2755_sample_t sample;
volatile float duty_abc[3] = {0.5f, 0.5f, 0.5f};

static void curr_loop_isr(void);
void VF_OPEN_LOOP_TEST(float omega_ref);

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
    g_cordic_err_count = 0U;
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
    float sin_theta;
    float cos_theta;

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
    if (bsp_cordic_sincos(theta_e_rad, &sin_theta, &cos_theta) == false)
{
    sin_theta = 0.0f;
    cos_theta = 1.0f;
    g_cordic_err_count++;
}
    g_enc_raw = enc_raw;
    g_theta_m_rad = theta_m_rad;
    g_theta_e_rad = theta_e_rad;
    g_loop_isr_count++;

if ((g_loop_isr_count % 1000U) == 0U)
{
    if (enc_vce2755_read(&sample) == true)
    {
        g_vce_spi_ok = 1U;
        g_vce_raw18 = sample.raw18;
        g_vce_smf = sample.smf;
        enc_vce2755_raw_to_angles(sample.raw18,0U,&g_vce_theta_m_rad,&g_vce_theta_e_rad);
    }
    else
    {
        g_vce_spi_ok = 0U;
    }
}
#if APP_OPENLOOP_TEST
    static float omega_ref = 0.0f;
    const float omega_step = 60.0f * 0.00005f;
    const float omega_target = 150.0f;

    if (omega_ref < omega_target)
    {
        omega_ref += omega_step;
    }
    VF_OPEN_LOOP_TEST(omega_ref);
#endif
}

void VF_OPEN_LOOP_TEST(float omega_ref)
{
    const float U_start = 0.8f; // 起始电压幅值
    const float k = 0.0016f; // VF 比例系数：电压 / 电角速度
    const float U_max = g_vbus_v/CD_SQRT3_F; // 最大电压幅值
    static float theta_e = 0.0f; // 电角度
    float U = U_start+k*omega_ref;
    float v_alpha = 0.0f;
    float v_beta = 0.0f;
    float duty_abc[3] = {0.5f, 0.5f, 0.5f};

    if (U > U_max)U = U_max;
    if(U < 0.0f)U = 0.0f;
  
    theta_e += omega_ref * 0.00005f; // 50us 采样周期
    if (theta_e > CD_TWO_PI_F)
    {
        theta_e -= CD_TWO_PI_F;
    }
    else if (theta_e < 0.0f)
    {
        theta_e += CD_TWO_PI_F;
    }
    float sin_theta, cos_theta;
    if (bsp_cordic_sincos(theta_e, &sin_theta, &cos_theta) == false)
    {
        sin_theta = 0.0f;
        cos_theta = 1.0f;
        g_cordic_err_count++;
    }
    foc_inv_park(U, 0.0f, sin_theta, cos_theta, &v_alpha, &v_beta);
    foc_svpwm(v_alpha, v_beta, g_vbus_v, duty_abc);
    bsp_pwm_set_duty(duty_abc[0], duty_abc[1], duty_abc[2]);
}
/*
void VF_OPEN_LOOP_TEST(float omega_ref,float *U,float *theta_e)
{
    const float U_start = 0.3f; // 起始电压幅值
    const float k = 0.0025f; // VF 比例系数：电压 / 电角速度
    const float U_max = g_vbus_v/CD_SQRT3_F; // 最大电压幅值
    *U = U_start+k*omega_ref;

    if (*U > U_max)*U = U_max;
    if(*U < 0.0f)*U = 0.0f;
  
    *theta_e += omega_ref * 0.00005f; // 50us 采样周期
    if (*theta_e > CD_TWO_PI_F)
    {
        *theta_e -= CD_TWO_PI_F;
    }
    else if (*theta_e < 0.0f)
    {
        *theta_e += CD_TWO_PI_F;
    }
}
    static float U;
    static float theta_e;
    float duty_abc[3] = {0.5f, 0.5f, 0.5f};
    float v_alpha = 0.0f;
    float v_beta = 0.0f;
    float sin_theta, cos_theta;
    VF_OPEN_LOOP_TEST(omega_ref,&U,&theta_e);
    if (bsp_cordic_sincos(theta_e, &sin_theta, &cos_theta) == false)
    {
        sin_theta = 0.0f;
        cos_theta = 1.0f;
        g_cordic_err_count++;
    }
    foc_inv_park(U, 0.0f, sin_theta, cos_theta, &v_alpha, &v_beta);
    foc_svpwm(v_alpha, v_beta, g_vbus_v, duty_abc);
    bsp_pwm_set_duty(duty_abc[0], duty_abc[1], duty_abc[2]);
*/

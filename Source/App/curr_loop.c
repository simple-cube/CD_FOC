#include "App/curr_loop.h"
#include "BSP/bsp_cordic.h"
#include "BSP/bsp_adc.h"
#include "Drivers/afe.h"
#include "MotorCtrl/foc/foc_svpwm.h"
#include "MotorCtrl/foc/foc_math.h"
#include "Config/app_cfg.h"
#include "BSP/bsp_pwm.h"
#include "Drivers/enc.h"
#include "MotorCtrl/mc_core.h"
#include "MotorCtrl/observer/obs_pll.h"

volatile uint32_t g_loop_isr_count = 0U;
volatile uint16_t g_adc_ia_raw = 0U;
volatile uint16_t g_adc_ib_raw = 0U;
volatile uint16_t g_adc_ic_raw = 0U;
volatile uint16_t g_adc_vbus_raw = 0U;
volatile float g_ia_a = 0.0f;
volatile float g_ib_a = 0.0f;
volatile float g_ic_a = 0.0f;
volatile float g_vbus_v = 0.0f;
volatile float g_theta_m_rad = 0.0f;
volatile float g_theta_e_rad = 0.0f;
volatile uint32_t g_cordic_err_count = 0U;

volatile uint32_t g_encoder_zero_raw = 0U;
volatile uint32_t g_encoder_raw = 0U;
volatile uint8_t  g_encoder_ok = 0U;
volatile uint8_t  g_encoder_weak_field = 0U;

obs_pll_t g_pll;

volatile float g_speed_e_rad_s = 0.0f;   /* 电角速度 */
volatile float g_speed_m_rad_s = 0.0f;   /* 机械角速度 */
volatile float g_speed_rpm = 0.0f;       /* 机械转速 */

uint8_t g_pll_ok = 0U;
static uint8_t s_pll_started = 0U;

enc_sample_t sample;

volatile float duty_abc[3] = {0.5f, 0.5f, 0.5f};

mc_t g_mc;  
mc_params_t g_mc_params = {
    .ts_s = 0.00005f,          // 50 us
    .i_max_a = 1.0f,         // 最大电流，单位 A
    .mod_max = APP_PWM_DUTY_MAX, // 最大调制比(相对vbus/√3的电压比例)
    .kp_i = 0.2953f,             // 比例增益
    .ki_i = 1476.5f,           // 积分增益
    .kaw_i = 5000.0f,          // 反算抗饱和增益，通常设置为 Ki/Kp
    .i_trip_a = 2.0f,        // 过流保护阈值，单位 A
    .vbus_min_v = 10.0f,      // 欠压保护阈值，单位 V
    .vbus_max_v = 30.0f       // 过压保护阈值，单位 V
};
mc_input_t mc_in;
mc_output_t mc_out;

static void curr_loop_isr(void);
void VF_OPEN_LOOP_TEST(float omega_ref);

void curr_loop_init(void)
{
    bsp_adc_set_callback(curr_loop_isr);
    mc_init(&g_mc, &g_mc_params);
    g_loop_isr_count = 0U;
    g_adc_ia_raw = 0U;
    g_adc_ib_raw = 0U;
    g_adc_ic_raw = 0U;
    g_adc_vbus_raw = 0U;
    g_ia_a = 0.0f;
    g_ib_a = 0.0f;
    g_ic_a = 0.0f;
    g_vbus_v = 0.0f;
    g_theta_m_rad = 0.0f;
    g_theta_e_rad = 0.0f;
    g_cordic_err_count = 0U;
    g_encoder_zero_raw = APP_ENCODER_ZERO_RAW;
    g_encoder_raw = 0U;
    g_encoder_ok = 0U;
    g_encoder_weak_field = 0U;

    g_pll_ok = obs_pll_init(&g_pll, 1000.0f, 0.00005f) ? 1U : 0U;
    s_pll_started = 0U;
    g_speed_e_rad_s = 0.0f;
    g_speed_m_rad_s = 0.0f;
    g_speed_rpm = 0.0f;
}
/**
 * @brief 启动电流环
 * 
 * @param iq_ref_a 
 */
void curr_loop_start_current(float iq_ref_a)
{
    mc_enable_current(&g_mc);
    mc_set_current_ref(&g_mc, 0.0f, iq_ref_a);
}

uint8_t curr_loop_get_fault_flags(void)
{
    return mc_out.fault_flags;
}
/*
 * 由 BSP 的 ADC 适配函数在注入序列转换完成后调用。
 * 当前阶段只保存原始码值，后续再把 FOC 加在这里。
 */
static void curr_loop_isr(void)
{
    bsp_adc_raw_t raw;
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
    g_loop_isr_count++;

    if (enc_read(&sample) == true)
    {
        g_encoder_ok = 1U;
        g_encoder_raw = sample.raw;
        g_encoder_weak_field = sample.weak_field ? 1U : 0U;

        enc_raw_to_angles(sample.raw,g_encoder_zero_raw,&theta_m_rad,&theta_e_rad);
        g_theta_m_rad = theta_m_rad;
        g_theta_e_rad = theta_e_rad;

        if (bsp_cordic_sincos(theta_e_rad, &sin_theta, &cos_theta) == false)
        {
            sin_theta = 0.0f;
            cos_theta = 1.0f;
            g_encoder_ok=0;
            g_cordic_err_count++;
        }
    }
    else
    {
        g_encoder_ok = 0U;
        sin_theta = 0.0f;
        cos_theta = 1.0f;
    }

    if (g_encoder_ok != 0U) 
    {
        if (s_pll_started == 0U)
        {
            /* 第一次有效角度：直接对齐，避免从 0° 慢慢锁 */
            obs_pll_reset(&g_pll, g_theta_e_rad);
            s_pll_started = 1U;
        }
        else
        {
            obs_pll_update(&g_pll, g_theta_e_rad);
        }

        g_speed_e_rad_s = g_pll.vel_rad_s;
        g_speed_m_rad_s = g_speed_e_rad_s / APP_MOTOR_POLE_PAIRS;
        g_speed_rpm = g_speed_m_rad_s * 60.0f / CD_TWO_PI_F;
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
#else
    mc_in.i_abc_a[0] = g_ia_a;
    mc_in.i_abc_a[1] = g_ib_a;
    mc_in.i_abc_a[2] = g_ic_a;
    mc_in.vbus_v = g_vbus_v;
    mc_in.sin_theta = sin_theta;
    mc_in.cos_theta = cos_theta;
    mc_in.encoder_ok = g_encoder_ok;
    mc_in.encoder_weak_field = g_encoder_weak_field;
    mc_step(&g_mc, &mc_in, &mc_out);
    bsp_pwm_set_duty(mc_out.duty_abc_a[0], mc_out.duty_abc_a[1], mc_out.duty_abc_a[2]);
#endif
}

void VF_OPEN_LOOP_TEST(float omega_ref)
{
    const float U_start = 0.6f; // 起始电压幅值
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

#include "MotorCtrl/mc_internal.h"
#include "Common/cd_math.h"

#include <math.h>

static float mc_fb_wrap_2pi(float angle_rad)
{
    while (angle_rad >= CD_TWO_PI_F)
    {
        angle_rad -= CD_TWO_PI_F;
    }
    while (angle_rad < 0.0f)
    {
        angle_rad += CD_TWO_PI_F;
    }
    return angle_rad;
}

static float mc_fb_wrap_pi(float angle_rad)
{
    while (angle_rad > CD_PI_F)
    {
        angle_rad -= CD_TWO_PI_F;
    }
    while (angle_rad < -CD_PI_F)
    {
        angle_rad += CD_TWO_PI_F;
    }
    return angle_rad;
}

/*
 * 相电流与母线反馈。
 * 当前硬件直接由 App 完成 ADC 换算，这里先做数据归集和母线保存。
 * faults 参数保留参考工程接口，后续可加入三相电流和检查。
 */
float mc_fb_phase_current(mc_t *self,
                          const mc_input_t *in,
                          float i_abc[3],
                          uint32_t *faults)
{
    float i_sum;

    (void)faults;
    if ((self == 0) || (in == 0) || (i_abc == 0))
    {
        return 0.0f;
    }

    i_abc[0] = in->i_abc_a[0];
    i_abc[1] = in->i_abc_a[1];
    i_abc[2] = in->i_abc_a[2];
    self->vbus_v = in->vbus_v;
    i_sum = i_abc[0] + i_abc[1] + i_abc[2];
    return i_sum;
}

/*
 * 电机侧编码器反馈：
 * 原始值 → 机械角（含方向）→ 圈数 → PLL → 电角度/电角速度。
 *
 * 零点只在最后从电角度中减去，不参与 PLL 跟踪，这样重新标定零点时
 * PLL 不会被瞬时角度跳变打乱；这也与关节工程的 offset 处理一致。
 */
void mc_fb_encoder_m(mc_t *self, const mc_input_t *in)
{
    uint32_t bits;
    uint32_t counts;
    uint32_t mask;
    uint32_t raw;
    float theta_pred;
    float theta_meas;
    float theta_used;
    float zero_rad;
    bool angle_ok = false;

    if ((self == 0) || (in == 0))
    {
        return;
    }

    bits = in->enc_m_bits;
    if ((bits == 0U) || (bits > 24U))
    {
        if (self->enc_m_err_cnt < 65535U)
        {
            self->enc_m_err_cnt++;
        }
        return;
    }

    counts = 1UL << bits;
    mask = counts - 1UL;
    theta_pred = mc_fb_wrap_2pi(self->theta_m_rad
                                + (self->pll.vel_rad_s * self->params.ts_s));

    if (in->is_enc_m_ok != false)
    {
        raw = in->enc_m_raw & mask;
        self->theta_m_raw_rad = (float)raw * CD_TWO_PI_F / (float)counts;
        theta_meas = (self->params.enc_m_dir < 0.0f)
                     ? mc_fb_wrap_2pi(CD_TWO_PI_F - self->theta_m_raw_rad)
                     : self->theta_m_raw_rad;

        if (self->is_enc_m_init == 0U)
        {
            self->theta_m_rad = theta_meas;
            self->is_enc_m_init = 1U;
            self->enc_m_err_cnt = 0U;
            self->turns_m = 0;
            obs_pll_reset(&self->pll, theta_meas);
            angle_ok = true;
        }
        else if (fabsf(mc_fb_wrap_pi(theta_meas - theta_pred)) <= 0.5f)
        {
            float delta_rad = theta_meas - self->theta_m_rad;
            if (delta_rad < -CD_PI_F)
            {
                self->turns_m++;
            }
            else if (delta_rad > CD_PI_F)
            {
                self->turns_m--;
            }
            self->theta_m_rad = theta_meas;
            self->enc_m_err_cnt = 0U;
            angle_ok = true;
        }
    }

    if (self->is_enc_m_init != 0U)
    {
        if (angle_ok == false)
        {
            self->theta_m_rad = theta_pred;
            if (self->enc_m_err_cnt < 65535U)
            {
                self->enc_m_err_cnt++;
            }
        }

        obs_pll_update(&self->pll, self->theta_m_rad);

        theta_used = mc_fb_wrap_2pi(self->theta_m_rad
                                    + (self->pll.vel_rad_s * in->enc_age_s));
        zero_rad = (float)(self->params.enc_m_zero_raw & mask)
                   * CD_TWO_PI_F / (float)counts;
        if (self->params.enc_m_dir < 0.0f)
        {
            zero_rad = mc_fb_wrap_2pi(CD_TWO_PI_F - zero_rad);
        }

        self->theta_e_rad = mc_fb_wrap_2pi(
            (float)self->params.pole_pairs * (theta_used - zero_rad));
        self->omega_e_rad_s = (float)self->params.pole_pairs
                              * self->pll.vel_rad_s;
    }
    else if (self->enc_m_err_cnt < 65535U)
    {
        self->enc_m_err_cnt++;
    }
}

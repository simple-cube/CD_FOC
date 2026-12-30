#include "MotorCtrl/mc_core.h"
#include "Common/cd_math.h"
#include "MotorCtrl/mc_internal.h"
#include "MotorCtrl/protect/mprot.h"
void mc_init(mc_t *self, const mc_params_t *params)
{
    self->params = *params;
    self->mode = MC_MODE_DISABLED;
    self->is_initialized = 0U;
    self->vbus_v = 0.0f;
    self->theta_m_raw_rad = 0.0f;
    self->theta_m_rad = 0.0f;
    self->theta_e_rad = 0.0f;
    self->omega_e_rad_s = 0.0f;
    self->turns_m = 0;
    self->is_enc_m_init = 0U;
    self->enc_m_err_cnt = 0U;
    foc_pi_init(&self->pi_d, params->kp_i, params->ki_i, -params->mod_max * params->vbus_min_v / CD_SQRT3_F, params->mod_max * params->vbus_max_v / CD_SQRT3_F);
    foc_pi_init(&self->pi_q, params->kp_i, params->ki_i, -params->mod_max * params->vbus_min_v / CD_SQRT3_F, params->mod_max * params->vbus_max_v / CD_SQRT3_F);
    foc_pi_init(&self->pi_speed,params->spd_kp_a_rad_s,params->spd_ki_a_rad_s2,-params->spd_i_max_a,params->spd_i_max_a);
    self->id_ref_a = 0.0f;
    self->iq_ref_a = 0.0f;
    self->i_alpha_a = 0.0f;
    self->i_beta_a = 0.0f;
    self->id_a = 0.0f;
    self->iq_a = 0.0f;
    self->vd_v = 0.0f;
    self->vq_v = 0.0f;
    self->v_alpha_v = 0.0f;
    self->v_beta_v = 0.0f;
    self->fault_flags = MC_FAULT_NONE;
    self->pi_d.ts_s = params->ts_s;
    self->pi_q.ts_s = params->ts_s;
    self->pi_speed.ts_s = 0.001f;
    foc_pi_set_kaw(&self->pi_d, params->kaw_i);
    foc_pi_set_kaw(&self->pi_q, params->kaw_i);
    foc_pi_reset(&self->pi_d);
    foc_pi_reset(&self->pi_q);

    if (obs_pll_init(&self->pll, params->pll_bw_rad_s, params->ts_s) == false)
    {
        return;
    }
    self->is_initialized = 1U;
}


void mc_enable_current(mc_t *self)
{
    if (self->is_initialized == 1) {
        self->mode = MC_MODE_CURRENT;
        self->fault_flags = MC_FAULT_NONE;
        self->id_ref_a = 0.0f;
        self->iq_ref_a = 0.0f;
        self->vd_v = 0.0f;
        self->vq_v = 0.0f;
        self->v_alpha_v = 0.0f;
        self->v_beta_v = 0.0f;
        foc_pi_reset(&self->pi_d);
        foc_pi_reset(&self->pi_q);
    }
}

void mc_set_current_ref(mc_t *self, float id_ref_a, float iq_ref_a)
{
    if(self->is_initialized == 0) return;
    self->id_ref_a = cd_clampf(id_ref_a, -self->params.i_max_a, self->params.i_max_a);
    self->iq_ref_a = cd_clampf(iq_ref_a, -self->params.i_max_a, self->params.i_max_a);  
}

void mc_disable(mc_t *self)
{
    self->mode = MC_MODE_DISABLED;
    self->id_ref_a = 0.0f;
    self->iq_ref_a = 0.0f;
    foc_pi_reset(&self->pi_d);
    foc_pi_reset(&self->pi_q);
    foc_pi_reset(&self->pi_speed);
}

void mc_step(mc_t *self, const mc_input_t *in, mc_output_t *out)
{
    float i_abc[3];
    uint32_t feedback_faults = 0U;

    if (out == 0)
    {
        return;
    }
    /* 先从安全零矢量开始 */
    out->duty_abc_a[0] = 0.5f;
    out->duty_abc_a[1] = 0.5f;
    out->duty_abc_a[2] = 0.5f;
    out->fault_flags = MC_FAULT_NONE;
    if ((self == 0) || (in == 0) || (self->is_initialized == 0))
    {
        out->fault_flags = MC_FAULT_INVALID_INPUT;
        return;
    }

    /* 参考工程顺序：相电流反馈 → 编码器/PLL → 按模式执行电流控制。 */
    (void)mc_fb_phase_current(self, in, i_abc, &feedback_faults);
    mc_fb_encoder_m(self, in);

    if ((in->is_enc_m_weak_field != false)
        || (self->enc_m_err_cnt >= MC_ENC_ERR_LIMIT))
    {
        self->fault_flags |= MC_FAULT_INVALID_INPUT;
    }

    out->fault_flags = self->fault_flags;

    /* 故障或未使能时不重新检查去清故障，直接返回 50% */
    if ((self->mode != MC_MODE_CURRENT) && (self->mode != MC_MODE_SPEED))
    {
        return;
    }
    if (self->fault_flags != MC_FAULT_NONE)
    {
        mc_disable(self);
        out->fault_flags = self->fault_flags;
        return;
    }

    /* 检查输入数据是否异常 */
    self->fault_flags = mprot_check_input(in, &self->params) | feedback_faults;
    if (self->is_enc_m_init == 0U)
    {
        self->fault_flags |= MC_FAULT_INVALID_INPUT;
    }

    if (self->fault_flags != MC_FAULT_NONE)
    {
        mc_disable(self);
        out->duty_abc_a[0] = 0.5f;
        out->duty_abc_a[1] = 0.5f;
        out->duty_abc_a[2] = 0.5f;
        out->fault_flags = self->fault_flags;
        return;
    }

    /* mc_current_control 内部完成 Clarke/Park、PI、电压圆、反 Park、SVPWM。 */
    mc_current_control(self, i_abc, out);

    out->fault_flags = self->fault_flags;
}

void mc_enable_speed(mc_t *self)
{
    if (self->is_initialized == 1) {
        self->id_ref_a = 0.0f;
        self->iq_ref_a = 0.0f;
        self->vd_v = 0.0f;
        self->vq_v = 0.0f;
        self->v_alpha_v = 0.0f;
        self->v_beta_v = 0.0f;
        self->mode = MC_MODE_SPEED;
        self->fault_flags = MC_FAULT_NONE;
        self->speed_ref_m_rad_s = 0;
        foc_pi_reset(&self->pi_d);
        foc_pi_reset(&self->pi_q);
        foc_pi_reset(&self->pi_speed);
    }    
}

void mc_set_speed_ref(mc_t *self,float speed_ref_rad)
{
    self->speed_ref_m_rad_s = speed_ref_rad;
}

void mc_speed_step(mc_t *self)
{
    float speed_error;
    float iq_ref;

    if ((self == 0) || (self->mode != MC_MODE_SPEED))
    {
        return;
    }

    speed_error = self->speed_ref_m_rad_s - self->pll.vel_rad_s;
    iq_ref = foc_pi_update(&self->pi_speed, speed_error);
    mc_set_current_ref(self, 0.0f, iq_ref);
}
#include "MotorCtrl/mc_core.h"
#include "Common/cd_math.h"
#include "MotorCtrl/mc_internal.h"
#include "MotorCtrl/protect/mprot.h"
void mc_init(mc_t *self, const mc_params_t *params)
{
    self->params = *params;
    self->mode = MC_MODE_DISABLED;
    foc_pi_init(&self->pi_d, params->kp_i, params->ki_i, -params->mod_max * params->vbus_min_v / CD_SQRT3_F, params->mod_max * params->vbus_max_v / CD_SQRT3_F);
    foc_pi_init(&self->pi_q, params->kp_i, params->ki_i, -params->mod_max * params->vbus_min_v / CD_SQRT3_F, params->mod_max * params->vbus_max_v / CD_SQRT3_F);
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
    self->is_initialized = 1;
    self->pi_d.ts_s = params->ts_s;
    self->pi_q.ts_s = params->ts_s;
    foc_pi_set_kaw(&self->pi_d, params->kaw_i);
    foc_pi_set_kaw(&self->pi_q, params->kaw_i);
    foc_pi_reset(&self->pi_d);
    foc_pi_reset(&self->pi_q);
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
}

void mc_step(mc_t *self, const mc_input_t *in, mc_output_t *out)
{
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

    out->fault_flags = self->fault_flags;

    /* 故障或未使能时不重新检查去清故障，直接返回 50% */
    if (self->mode != MC_MODE_CURRENT)
    {
        return;
    }
    /* 检查输入数据是否异常 */
    self->fault_flags = mprot_check_input(in, &self->params);

    if (self->fault_flags != MC_FAULT_NONE)
    {
        mc_disable(self);
        out->duty_abc_a[0] = 0.5f;
        out->duty_abc_a[1] = 0.5f;
        out->duty_abc_a[2] = 0.5f;
        out->fault_flags = self->fault_flags;
        return;
    }

    /* 更新 Clarke/Park 反馈 ，输出id、iq*/
    mc_feedback_update(self, in);     

    /* 根据模式执行控制 */
    switch (self->mode)
    {
        case MC_MODE_CURRENT:
            mc_current_control(self, in, out);   //PI + 电压圆 + 反 Park + SVPWM
            break;

        case MC_MODE_DISABLED:
        default:
            out->duty_abc_a[0] = 0.5f;
            out->duty_abc_a[1] = 0.5f;
            out->duty_abc_a[2] = 0.5f;
            break;
    }

    out->fault_flags = self->fault_flags;
}

#include "MotorCtrl/mc_internal.h"
#include "MotorCtrl/foc/foc_math.h"
#include "MotorCtrl/foc/foc_svpwm.h"
#include "Common/cd_math.h"
#include <math.h>
/**
 * @brief 三相电流经 Clarke/Park 得到 id/iq，再经过 PI、反 Park 和 SVPWM
 *
 * @param self  电机控制实例（使用 theta_e_rad、vbus_v、id_ref_a/iq_ref_a）
 * @param i_abc 本拍三相电流 [A]
 * @param out   输出三相占空比
 */
void mc_current_control(mc_t *self, const float i_abc[3], mc_output_t *out)
{
    float sin_theta;
    float cos_theta;
    float vmax;
    float vq_max_sq;
    float vq_max;

    if ((self == 0) || (i_abc == 0) || (out == 0))
    {
        return;
    }

    /* 由反馈层算出的电角度生成 sin/cos（Common 层数学接口）。 */
    cd_sincosf(self->theta_e_rad, &sin_theta, &cos_theta);
    foc_clarke(i_abc[0], i_abc[1], &self->i_alpha_a, &self->i_beta_a);
    foc_park(self->i_alpha_a, self->i_beta_a,
             sin_theta, cos_theta, &self->id_a, &self->iq_a);

    /*电压圆半径*/
    vmax = self->params.mod_max * self->vbus_v / CD_SQRT3_F;
    /* d 轴 PI */
    foc_pi_limit(&self->pi_d, -vmax, vmax);
    self->vd_v = foc_pi_update(&self->pi_d, self->id_ref_a - self->id_a);
    /* q 轴 PI */
    vq_max_sq = vmax * vmax - self->vd_v * self->vd_v;    //q方加d方小于等于圆半径平方
    if (vq_max_sq < 0.0f) vq_max_sq = 0.0f;
    vq_max = sqrtf(vq_max_sq);
    foc_pi_limit(&self->pi_q, -vq_max, vq_max);
    self->vq_v = foc_pi_update(&self->pi_q, self->iq_ref_a - self->iq_a);

    /* 反 Park */
    foc_inv_park(self->vq_v, self->vd_v, sin_theta, cos_theta,
                 &self->v_alpha_v, &self->v_beta_v);

    /* SVPWM */
    foc_svpwm(self->v_alpha_v, self->v_beta_v, self->vbus_v, out->duty_abc_a);


}

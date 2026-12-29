#include "MotorCtrl/mc_internal.h"
#include "MotorCtrl/foc/foc_math.h"
#include "MotorCtrl/foc/foc_svpwm.h"
#include "Common/cd_math.h"
#include <math.h>
/**
 * @brief 输入iq、id，经过pi控制器、反park闭环和svpwm输出三相占空比
 * 
 * @param self 
 * @param in 
 * @param out 输出三相占空比
 */
void mc_current_control(mc_t *self, const mc_input_t *in, mc_output_t *out)
{
    /*电压圆半径*/
    float vmax = self->params.mod_max * in->vbus_v / CD_SQRT3_F;
    /* d 轴 PI */
    foc_pi_limit(&self->pi_d, -vmax, vmax);
    self->vd_v = foc_pi_update(&self->pi_d, self->id_ref_a - self->id_a);
    /* q 轴 PI */
    float vq_max_sq = vmax * vmax - self->vd_v * self->vd_v;    //q方加d方小于等于圆半径平方
    if (vq_max_sq < 0.0f) vq_max_sq = 0.0f;
    float vq_max = sqrtf(vq_max_sq);
    foc_pi_limit(&self->pi_q, -vq_max, vq_max);
    self->vq_v = foc_pi_update(&self->pi_q, self->iq_ref_a - self->iq_a);

    /* 反 Park */
    foc_inv_park(self->vq_v, self->vd_v, in->sin_theta, in->cos_theta, &self->v_alpha_v, &self->v_beta_v);

    /* SVPWM */
    foc_svpwm(self->v_alpha_v, self->v_beta_v, in->vbus_v, out->duty_abc_a);


}
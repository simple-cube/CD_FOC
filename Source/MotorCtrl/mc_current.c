#include "MotorCtrl/mc_internal.h"
#include "MotorCtrl/foc/foc_math.h"
#include "MotorCtrl/foc/foc_svpwm.h"
#include "Common/cd_math.h"
#include <math.h>

void mc_current_control(mc_t *self, const mc_input_t *in, mc_output_t *out)
{
    /*电压圆半径*/
    float vmax = self->params.mod_max * in->vbus_v / CD_SQRT3_F;
    /* d 轴 PI */
    self->vd_v = foc_pi_update(&self->pi_d, self->id_ref_a - self->id_a);
    /* q 轴 PI */
    self->vq_v = foc_pi_update(&self->pi_q, self->iq_ref_a - self->iq_a);

    /* 反 Park */
    foc_inv_park(self->vq_v, self->vd_v, in->sin_theta, in->cos_theta, &self->v_alpha_v, &self->v_beta_v);

    /* SVPWM */
    foc_svpwm(self->v_alpha_v, self->v_beta_v, in->vbus_v, out->duty_abc_a);


}
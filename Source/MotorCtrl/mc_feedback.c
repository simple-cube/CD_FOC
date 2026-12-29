#include "MotorCtrl/mc_internal.h"
#include "MotorCtrl/foc/foc_math.h"
/**
 * @brief 输入三相电流经clarke和park变换输出id、iq
 * 
 * @param self 
 * @param in 
 */
void mc_feedback_update(mc_t *self, const mc_input_t *in)
{
    /* Clarke 变换 */
    foc_clarke(in->i_abc_a[0], in->i_abc_a[1], &self->i_alpha_a, &self->i_beta_a);
    /* Park 变换 */
    foc_park(self->i_alpha_a, self->i_beta_a, in->sin_theta, in->cos_theta, &self->id_a, &self->iq_a);
}
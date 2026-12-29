#ifndef MC_INTERNAL_H
#define MC_INTERNAL_H

#include "MotorCtrl/mc_types.h"
#include "MotorCtrl/mc_core.h"
#define MC_ENC_ERR_LIMIT          (20U)
float mc_fb_phase_current(mc_t *self, const mc_input_t *in,
                          float i_abc[3], uint32_t *faults);
void mc_fb_encoder_m(mc_t *self, const mc_input_t *in);
void mc_current_control(mc_t *self, const float i_abc[3], mc_output_t *out);
#endif /* MC_INTERNAL_H */

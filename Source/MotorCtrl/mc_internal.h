#ifndef MC_INTERNAL_H
#define MC_INTERNAL_H

#include "MotorCtrl/mc_types.h"
#include "MotorCtrl/mc_core.h"
void mc_feedback_update(mc_t *self, const mc_input_t *in);
void mc_current_control(mc_t *self, const mc_input_t *in, mc_output_t *out);
#endif /* MC_INTERNAL_H */
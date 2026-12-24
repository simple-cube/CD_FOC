#ifndef FOC_SVPWM_H
#define FOC_SVPWM_H
#include "Common/xsl_math.h"
#include "math.h"
void foc_svpwm(float v_alpha, float v_beta, float vbus_v, float duty[3]);

#endif /* FOC_SVPWM_H */
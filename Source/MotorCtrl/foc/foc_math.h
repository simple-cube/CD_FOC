#ifndef FOC_MATH_H
#define FOC_MATH_H
#include "Common/xsl_math.h"
#include "math.h"
static inline void foc_clarke(float ia, float ib, float *i_alpha, float *i_beta)
{
    *i_alpha = ia;
    *i_beta = XSL_INV_SQRT3_F * (ia + 2.0f * ib);
}
static inline void foc_park(float i_alpha, float i_beta, float sin_theta, float cos_theta, float *i_d, float *i_q)
{
    *i_d = i_alpha * cos_theta + i_beta * sin_theta;
    *i_q = -i_alpha * sin_theta + i_beta * cos_theta;
}
static inline void foc_inv_park(float v_q, float v_d, float sin_theta, float cos_theta, float *v_alpha, float *v_beta)
{
    *v_alpha = v_d * cos_theta - v_q * sin_theta;
    *v_beta = v_d * sin_theta + v_q * cos_theta;
}

#endif /* FOC_MATH_H */
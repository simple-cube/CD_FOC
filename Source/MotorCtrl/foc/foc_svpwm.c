#include "MotorCtrl/foc/foc_svpwm.h"
/**
 * @brief 反克拉克变换得出三相电压，再进行min-max零序注入
 * @param v_alpha Alpha-axis voltage
 * @param v_beta Beta-axis voltage
 * @param vbus_v Bus voltage
 * @param duty Duty cycles for the three phases
 */
void foc_svpwm(float v_alpha, float v_beta, float vbus_v, float duty[3])
{
    float v_a, v_b, v_c;
    float v_max, v_min, v_offset;

    // 反克拉克变换
    v_a = v_alpha;
    v_b = -0.5f * v_alpha + XSL_SQRT3_2_F * v_beta;
    v_c = -0.5f * v_alpha - XSL_SQRT3_2_F * v_beta;

    // 找到最大值和最小值
    v_max = fmaxf(fmaxf(v_a, v_b), v_c);
    v_min = fminf(fminf(v_a, v_b), v_c);

    // 计算零序分量
    v_offset = 0.5f * (v_max + v_min);

    // 注入零序分量
    duty[0] = xsl_clampf((v_a - v_offset) / vbus_v + 0.5f, 0.0f, 1.0f); // A相占空比
    duty[1] = xsl_clampf((v_b - v_offset) / vbus_v + 0.5f, 0.0f, 1.0f); // B相占空比
    duty[2] = xsl_clampf((v_c - v_offset) / vbus_v + 0.5f, 0.0f, 1.0f); // C相占空比
}

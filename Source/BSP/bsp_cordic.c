#include "BSP/bsp_cordic.h"

#include "Common/cd_math.h"
#include "cordic.h"

static bool s_is_ready = false;

bool bsp_cordic_init(void)
{
    CORDIC_ConfigTypeDef cfg = {0};
    float sin_theta;
    float cos_theta;

    /* 选择余弦函数：两个输出依次为 cos、sin，二者都使用 Q1.31。 */
    cfg.Function = CORDIC_FUNCTION_COSINE;
    cfg.Precision = CORDIC_PRECISION_6CYCLES;
    cfg.Scale = CORDIC_SCALE_0;
    cfg.NbWrite = CORDIC_NBWRITE_1;
    cfg.NbRead = CORDIC_NBREAD_2;
    cfg.InSize = CORDIC_INSIZE_32BITS;
    cfg.OutSize = CORDIC_OUTSIZE_32BITS;

    if (HAL_CORDIC_Configure(&hcordic, &cfg) != HAL_OK)
    {
        s_is_ready = false;
        return false;
    }
    s_is_ready = true;

    /* 用 60° 做上电自检，防止输出顺序、缩放或符号配错却没人发现。 */
    if (bsp_cordic_sincos(CD_PI_F / 3.0f, &sin_theta, &cos_theta) == false)
    {
        s_is_ready = false;
        return false;
    }
    if ((sin_theta < 0.865f) || (sin_theta > 0.867f)
        || (cos_theta < 0.499f) || (cos_theta > 0.501f))
    {
        s_is_ready = false;
        return false;
    }
    return true;
}

bool bsp_cordic_sincos(float theta_rad, float *sin_theta, float *cos_theta)
{
    int32_t angle_raw;
    int32_t result[2];
    float angle_wrapped;

    if ((s_is_ready == false) || (sin_theta == 0) || (cos_theta == 0))
    {
        return false;
    }
    if (!(theta_rad >= -CD_TWO_PI_F) || !(theta_rad <= CD_TWO_PI_F))
    {
        return false;
    }

    /* 硬件三角函数的角度映射以 π 为 1.0，先把输入折到 [-π, π)。 */
    angle_wrapped = theta_rad;
    if (angle_wrapped >= CD_PI_F)
    {
        angle_wrapped -= CD_TWO_PI_F;
    }
    else if (angle_wrapped < -CD_PI_F)
    {
        angle_wrapped += CD_TWO_PI_F;
    }

    /* 留一点边界余量，避免 float 舍入后得到 +2^31 溢出 int32_t。 */
    if (angle_wrapped > (CD_PI_F - 1.0e-5f))
    {
        angle_wrapped = CD_PI_F - 1.0e-5f;
    }
    else if (angle_wrapped < -(CD_PI_F - 1.0e-5f))
    {
        angle_wrapped = -(CD_PI_F - 1.0e-5f);
    }

    angle_raw = (int32_t)(angle_wrapped * (2147483648.0f / CD_PI_F));
    if (HAL_CORDIC_Calculate(&hcordic, &angle_raw, result, 1U, 10U) != HAL_OK)
    {
        return false;
    }

    /* 当前配置为 COSINE 功能：result[0] 是 cos，result[1] 是 sin。 */
    *cos_theta = (float)result[0] / 2147483648.0f;
    *sin_theta = (float)result[1] / 2147483648.0f;
    return true;
}

/*
 * Common 层声明的 sin/cos 接口，由 BSP 用硬件 CORDIC 实现。
 * MotorCtrl 只 include cd_math.h；真正依赖 HAL/CORDIC 的代码仍留在 BSP。
 */
void cd_sincosf(float angle_rad, float *sin_value, float *cos_value)
{
    if ((sin_value == 0) || (cos_value == 0))
    {
        return;
    }

    if (bsp_cordic_sincos(angle_rad, sin_value, cos_value) == false)
    {
        /* 保持与旧电流环故障兜底一致：异常时给出零角度。 */
        *sin_value = 0.0f;
        *cos_value = 1.0f;
    }
}

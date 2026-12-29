#include "MotorCtrl/protect/mprot.h"
#include <math.h>

uint8_t mprot_check_input(const mc_input_t *in,
                          const mc_params_t *params)
{
    uint8_t faults = MC_FAULT_NONE;
    uint32_t k;
    float trig_norm;

    if ((in == 0) || (params == 0))
    {
        return MC_FAULT_INVALID_INPUT;
    }

    /* 母线电压：NaN、Inf、欠压、过压都算母线故障 */
    if ((isfinite(in->vbus_v) == 0)
        || (in->vbus_v < params->vbus_min_v)
        || (in->vbus_v > params->vbus_max_v))
    {
        faults |= MC_FAULT_VBUS;
    }

    /* 三相电流逐个检查 */
    for (k = 0U; k < 3U; k++)
    {
        float current = in->i_abc_a[k];

        if (isfinite(current) == 0)
        {
            /* NaN 或 Inf 说明采样/计算已经坏了 */
            faults |= MC_FAULT_INVALID_INPUT;
        }
        else if (fabsf(current) > params->i_trip_a)
        {
            faults |= MC_FAULT_OVERCURRENT;
        }
    }

    /* sin/cos：先查非法数，再查 sin²+cos² 是否接近 1 */
    if ((isfinite(in->sin_theta) == 0)
        || (isfinite(in->cos_theta) == 0))
    {
        faults |= MC_FAULT_INVALID_INPUT;
    }
    else
    {
        trig_norm = in->sin_theta * in->sin_theta
                  + in->cos_theta * in->cos_theta;

        if ((isfinite(trig_norm) == 0)
            || (fabsf(trig_norm - 1.0f) > 0.05f))
        {
            faults |= MC_FAULT_INVALID_INPUT;
        }
    }

    if ((in->encoder_ok == 0U) || (in->encoder_weak_field != 0U))
{
    faults |= MC_FAULT_INVALID_INPUT;   // 或以后单独定义编码器故障位
}

    return faults;
}
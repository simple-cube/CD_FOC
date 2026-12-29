#include "MotorCtrl/protect/mprot.h"
#include <math.h>

uint8_t mprot_check_input(const mc_input_t *in,
                          const mc_params_t *params)
{
    uint8_t faults = MC_FAULT_NONE;
    uint32_t k;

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

    /* sin/cos 由 Common 层根据 theta_e_rad 计算，不再从输入传入。 */
    if (in->is_enc_m_weak_field != false)
    {
        faults |= MC_FAULT_INVALID_INPUT;
    }

    return faults;
}

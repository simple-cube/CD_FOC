#include "Drivers/enc_abz.h"

#include "Common/xsl_math.h"
#include "Config/app_cfg.h"

void enc_abz_decode(uint16_t raw_count, float *theta_m_rad, float *theta_e_rad)
{
    uint32_t mech_count;
    uint32_t elec_count;
    const float rad_per_count =
        XSL_TWO_PI_F / (float)APP_ENCODER_COUNTS_PER_REV;

    mech_count = (uint32_t)raw_count % APP_ENCODER_COUNTS_PER_REV;

    /* 方向可以通过 app_cfg.h 的 APP_ENCODER_DIR 取反。 */
    if (APP_ENCODER_DIR < 0)
    {
        mech_count = (APP_ENCODER_COUNTS_PER_REV - mech_count)
                     % APP_ENCODER_COUNTS_PER_REV;
    }

    *theta_m_rad = (float)mech_count * rad_per_count;

    /* 极对数为整数：机械角乘极对数，再按一圈取模即可。 */
    elec_count = (mech_count * (uint32_t)APP_MOTOR_POLE_PAIRS)
                 % APP_ENCODER_COUNTS_PER_REV;
    *theta_e_rad = (float)elec_count * rad_per_count;
}

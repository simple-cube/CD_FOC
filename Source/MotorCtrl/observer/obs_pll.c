#include "MotorCtrl/observer/obs_pll.h"
#include "Common/cd_math.h"

/* 把角度差折到 [-π, π]，避免跨越 0/2π 时产生假的大误差。 */
static float obs_pll_wrap_pi(float angle_rad)
{
    while (angle_rad > CD_PI_F)
    {
        angle_rad -= CD_TWO_PI_F;
    }
    while (angle_rad < -CD_PI_F)
    {
        angle_rad += CD_TWO_PI_F;
    }
    return angle_rad;
}

/* 把单圈角度折到 [0, 2π)，避免估计角度长期累加后 float 精度变差。 */
static float obs_pll_wrap_2pi(float angle_rad)
{
    while (angle_rad >= CD_TWO_PI_F)
    {
        angle_rad -= CD_TWO_PI_F;
    }
    while (angle_rad < 0.0f)
    {
        angle_rad += CD_TWO_PI_F;
    }
    return angle_rad;
}

bool obs_pll_init(obs_pll_t *self, float bw_rad_s, float ts_s)
{
    if ((self == 0) || (!(ts_s > 0.0f)) || (!(bw_rad_s > 0.0f))
        || (!(bw_rad_s < (OBS_PLL_BW_TS_MAX / ts_s))))
    {
        return false;
    }

    self->ts_s = ts_s;
    obs_pll_set_bw(self, bw_rad_s);
    obs_pll_reset(self, 0.0f);
    return true;
}

void obs_pll_set_bw(obs_pll_t *self, float bw_rad_s)
{
    if ((self == 0) || (!(bw_rad_s > 0.0f)))
    {
        return;
    }
    if (!(self->ts_s > 0.0f) || (!(bw_rad_s < (OBS_PLL_BW_TS_MAX / self->ts_s))))
    {
        return;
    }

    /* 临界阻尼二阶系统：Kp = 2ωn，Ki = ωn²。 */
    self->kp = 2.0f * bw_rad_s;
    self->ki = bw_rad_s * bw_rad_s;
}

void obs_pll_reset(obs_pll_t *self, float pos_rad)
{
    if (self == 0)
    {
        return;
    }
    self->pos_rad = obs_pll_wrap_2pi(pos_rad);
    self->vel_rad_s = 0.0f;
}

void obs_pll_update(obs_pll_t *self, float pos_meas_rad)
{
    float error_rad;

    if (self == 0)
    {
        return;
    }

    error_rad = obs_pll_wrap_pi(pos_meas_rad - self->pos_rad);
    self->vel_rad_s += self->ki * error_rad * self->ts_s;
    self->pos_rad = obs_pll_wrap_2pi(self->pos_rad + ((self->vel_rad_s + self->kp * error_rad) * self->ts_s));
}

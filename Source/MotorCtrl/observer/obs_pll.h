#ifndef OBS_PLL_H
#define OBS_PLL_H

#include <stdbool.h>

/*
 * 二阶角度跟踪锁相环（PLL）。
 *
 * 只跟踪单圈角度 [0, 2π)，速度单位为 rad/s，适用于编码器测速。
 * 参考关节工程 MotorCtrl/observer/obs_pll.c 的临界阻尼实现，
 * 使用本工程的 cd_* 公共库。
 */
#define OBS_PLL_BW_TS_MAX       (0.2f)   /* 带宽上限 ωn·Ts，保证离散稳定 */

typedef struct
{
    float kp;            /* 比例增益，单位 1/s */
    float ki;            /* 积分增益，单位 1/s² */
    float ts_s;          /* 更新周期，单位 s */
    float pos_rad;       /* 估计角度 [0, 2π) */
    float vel_rad_s;     /* 估计角速度 [rad/s] */
} obs_pll_t;

/*
 * 初始化 PLL。
 * bw_rad_s 为自然频率 ωn（rad/s），必须大于 0 且小于 0.2 / ts_s。
 * 成功返回 true，参数非法返回 false 且不修改实例。
 */
bool obs_pll_init(obs_pll_t *self, float bw_rad_s, float ts_s);

/* 修改带宽并保持临界阻尼（Kp=2ωn，Ki=ωn²）。非法带宽忽略。 */
void obs_pll_set_bw(obs_pll_t *self, float bw_rad_s);

/* 把估计角度对齐到 pos_rad，估算速度清零。 */
void obs_pll_reset(obs_pll_t *self, float pos_rad);

/*
 * 每拍调用一次，输入单圈测量角度 pos_meas_rad。
 * 更新公式：
 *   e = wrap_pi(pos_meas - pos)
 *   vel += Ki * e * Ts
 *   pos = wrap_2pi(pos + (vel + Kp * e) * Ts)
 */
void obs_pll_update(obs_pll_t *self, float pos_meas_rad);

#endif /* OBS_PLL_H */

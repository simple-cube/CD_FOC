#ifndef BSP_CORDIC_H
#define BSP_CORDIC_H

#include <stdbool.h>

/* 配置 CORDIC 外设并做一次自检，初始化成功后返回 true。 */
bool bsp_cordic_init(void);

/*
 * 用 CORDIC 计算一对 sin/cos：
 * theta_rad 必须在 [-2π, 2π] 内，函数内部折到 [-π, π) 后送入硬件。
 */
bool bsp_cordic_sincos(float theta_rad, float *sin_theta, float *cos_theta);

#endif

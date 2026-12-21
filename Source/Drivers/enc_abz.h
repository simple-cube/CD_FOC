#ifndef ENC_ABZ_H
#define ENC_ABZ_H

#include <stdint.h>

/*
 * TIM3 的 CNT 原始计数换成单圈角度：
 * theta_m_rad 为机械角，theta_e_rad 为电角度，都归一化到 [0, 2π)。
 * 当前还没有做电角度对零，因此电角度的绝对零点暂时不具物理意义。
 */
void enc_abz_decode(uint16_t raw_count, float *theta_m_rad, float *theta_e_rad);

#endif

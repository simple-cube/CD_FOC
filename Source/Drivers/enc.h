#ifndef ENC_H
#define ENC_H

#include <stdbool.h>
#include <stdint.h>

/*
 * 通用编码器接口。
 *
 * 当前 enc.c 的实现对应 VCE2755（18 位角度，14 位有效分辨率）。
 * App/MotorCtrl 只依赖本头文件；以后更换编码器时保持这里的接口不变，
 * 修改 enc.c 的函数体以及 BSP 层的硬件传输即可。
 */
typedef struct
{
    uint32_t raw;        /* 原始角度计数，范围和分辨率由当前编码器决定 */
    bool weak_field;     /* 弱磁或信号弱告警；不支持此功能的编码器恒为 false */
} enc_sample_t;

/*
 * 读取一帧编码器原始角度。
 * 当前实现是阻塞式 4 线 SPI；返回 false 表示通信失败。
 */
bool enc_read(enc_sample_t *sample);

/*
 * 把原始计数换算为机械角和电角度，均归一化到 [0, 2π)：
 *   raw、zero_raw 使用编码器自己的计数单位；
 *   zero_raw 是转子 d 轴对齐时的原始计数；
 *   方向、极对数和每圈计数由当前编码器驱动和配置决定。
 */
void enc_raw_to_angles(uint32_t raw,
                       uint32_t zero_raw,
                       float *theta_m_rad,
                       float *theta_e_rad);

/* 自上次复位以来编码器通信失败累计次数。 */
uint32_t enc_error_count(void);

/* 当前编码器每机械圈的原始计数，用于环形差值/平均等通用处理。 */
uint32_t enc_counts_per_rev(void);

#endif /* ENC_H */

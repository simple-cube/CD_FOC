#ifndef ENC_VCE2755_H
#define ENC_VCE2755_H

#include <stdbool.h>
#include <stdint.h>

/* VCE2755 角度寄存器为 18 位格式，手册说明有效分辨率为 14 位。 */
#define ENC_VCE2755_ANGLE_BITS           (18U)
#define ENC_VCE2755_COUNTS_PER_REV       (1UL << ENC_VCE2755_ANGLE_BITS)

typedef struct
{
    uint32_t raw18;    /* 18 位角度值，0～262143 */
    uint8_t smf;      /* 弱磁告警位：1 表示磁场过弱 */
    uint8_t bte;      /* 内部状态位，见手册寄存器 0x05 */
    uint8_t crc;      /* 器件返回的 4 位 CRC，当前版本只保存不校验 */
} enc_vce2755_sample_t;

/*
 * 读取一帧角度：4 线 SPI 下先发 0x83，再读寄存器 0x03、0x04、0x05。
 * 当前为阻塞式传输，适合上电自检和低速调试验证，不在 20 kHz 中断里长期使用。
 */
bool enc_vce2755_read(enc_vce2755_sample_t *sample);

/*
 * 把 18 位原始角度换算为机械角和电角度：
 *   raw18 和 zero_raw 的单位都是 1/262144 圈；
 *   zero_raw 是转子 d 轴对齐时的原始角度；
 *   方向使用 Config/app_cfg.h 的 APP_ENCODER_DIR，极对数使用 APP_MOTOR_POLE_PAIRS。
 */
void enc_vce2755_raw_to_angles(uint32_t raw18,
                               uint32_t zero_raw,
                               float *theta_m_rad,
                               float *theta_e_rad);

/* 自上次复位以来 SPI 收发失败累计次数，可在 Watch 窗口观察。 */
uint32_t enc_vce2755_spi_error_count(void);

#endif /* ENC_VCE2755_H */

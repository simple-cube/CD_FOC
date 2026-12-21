#ifndef AFE_H
#define AFE_H

#include <stdbool.h>
#include <stdint.h>

#include "BSP/bsp_adc.h"

/* 模拟前端标定状态。 */
typedef enum
{
    AFE_CALIB_IDLE = 0,
    AFE_CALIB_RUNNING,
    AFE_CALIB_DONE,
    AFE_CALIB_FAILED
} afe_calib_state_e;

/* 调试时可在 Watch 窗口直接观察。 */
extern volatile uint8_t g_afe_calib_state;
extern volatile float g_afe_offset_ia_raw;
extern volatile float g_afe_offset_ib_raw;
extern volatile float g_afe_offset_ic_raw;

/* 恢复标称零偏并清掉上次标定状态。 */
void afe_init(void);

/* 开始累计 n_samples 个零电流样本；必须保证采样时没有相电流。 */
void afe_calib_start(uint32_t n_samples);

/* 每个 ADC 中断调用一次；累计完成后自动计算零偏并检查范围。 */
void afe_calib_feed(const bsp_adc_raw_t *raw);

/*
 * 原始码值换成物理量：
 * i_abc_a[0..2] 对应 A/B/C 相电流 [A]，vbus_v 为母线电压 [V]。
 * 正方向暂定为“运放输出高于 1.65 V 为正”，后续再用实测确认。
 */
void afe_convert(const bsp_adc_raw_t *raw, float i_abc_a[3], float *vbus_v);

#endif

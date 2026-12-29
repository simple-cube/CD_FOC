#ifndef APP_ALIGN_H
#define APP_ALIGN_H

#include <stdint.h>

/* 编码器电角度零位标定结果。 */
typedef enum
{
    APP_ALIGN_OK = 0,
    APP_ALIGN_ERR_PARAM,
    APP_ALIGN_ERR_PRECONDITION,
    APP_ALIGN_ERR_ENCODER,
    APP_ALIGN_ERR_WEAK_FIELD,
    APP_ALIGN_ERR_OVERCURRENT,
    APP_ALIGN_ERR_HW_FAULT,
    APP_ALIGN_ERR_TIMEOUT
} app_align_result_e;

extern volatile uint8_t g_app_align_result;
extern volatile uint32_t g_app_align_zero_raw;

/*
 * 用固定 d 轴电压把转子吸到电角度 0，等待读数稳定后取平均 raw 作为零位。
 * 阻塞式函数，只能在没有 V/F/电流环写入 PWM 时，从主流程调用一次。
 * 成功时同时更新 g_encoder_zero_raw 和 *zero_raw_out。
 */
app_align_result_e app_encoder_zero_calibrate(float vd_v,
                                              uint32_t settle_ms,
                                              uint32_t timeout_ms,
                                              uint32_t *zero_raw_out);

#endif /* APP_ALIGN_H */

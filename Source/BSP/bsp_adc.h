#ifndef BSP_ADC_H
#define BSP_ADC_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint16_t ia_raw;
    uint16_t ib_raw;
    uint16_t ic_raw;
    uint16_t vbus_raw;
} bsp_adc_raw_t;

typedef void (*bsp_adc_callback_t)(void);

/* App 在这里注册中断主体；BSP 不反向包含 App 的头文件。 */
void bsp_adc_set_callback(bsp_adc_callback_t callback);

/* 执行 ADC2 单端校准；调用时 PWM 输出必须仍处于关闭状态。 */
bool bsp_adc_calibrate(void);

/* 启动 ADC2 注入转换；每次都由 TIM8 的 TRGO2 上升沿触发。 */
bool bsp_adc_start(void);

/* 必须在 ADC 注入组整串转换完成的中断上下文中调用。 */
void bsp_adc_read_injected(bsp_adc_raw_t *raw);

#endif

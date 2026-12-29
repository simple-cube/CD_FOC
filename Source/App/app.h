#ifndef APP_H
#define APP_H

#include <stdint.h>

#define APP_FAULT_NONE                (0U)
#define APP_FAULT_HW_LATCHED          (1U)   /* 清锁存后 PD2 仍为高 */
#define APP_FAULT_ADC_CALIB           (2U)   /* ADC2 校准返回错误 */
#define APP_FAULT_ENC_START           (3U)   /* TIM3 编码器启动返回错误 */
#define APP_FAULT_ADC_START           (4U)   /* ADC 注入组启动返回错误 */
#define APP_FAULT_HW_TRIP_RUNTIME     (5U)   /* 运行中 PD2 变高 */
#define APP_FAULT_AFE_CALIB_TIMEOUT   (6U)   /* 零偏标定等待超时 */
#define APP_FAULT_AFE_OFFSET_RANGE    (7U)   /* 零偏超出 1.65 V 附近的允许范围 */
#define APP_FAULT_CORDIC               (8U)   /* CORDIC 配置或上电自检失败 */
#define APP_FAULT_CURRENT_LOOP        (9U)   /* 电流环软件保护已封锁 PWM */

void app_init(void);
void app_loop(void);

extern volatile uint8_t g_app_init_ok;
extern volatile uint8_t g_app_fault_code;

#endif

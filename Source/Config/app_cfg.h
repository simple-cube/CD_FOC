#ifndef APP_CFG_H
#define APP_CFG_H

/* TIM8：170 MHz / (2 * 4250) = 20 kHz；RCR=1 时每个 PWM 周期更新一次。 */
#define APP_PWM_ARR                     (4250U)
#define APP_PWM_FREQ_HZ                 (20000U)

/*
 * 每个 PWM 周期采样三相电流和母线电压。
 * 占空比最大 85% 时，谷点附近至少留出 (1 - 0.85) * 50 us = 7.5 us 采样窗口。
 */
#define APP_PWM_DUTY_MAX                (0.85f)
#define APP_PWM_START_DUTY              (0.50f)   /* 三相占空比相同：线电压为零 */

/* 开发板 V1.1 模拟前端：5 mΩ 分流电阻，COS722 增益 10，1.65 V 静态偏置。 */
#define APP_SHUNT_OHM                   (0.005f)
#define APP_CURRENT_AMP_GAIN            (10.0f)
#define APP_ADC_VREF_V                  (3.3f)
#define APP_ADC_FULL_SCALE              (4096.0f)
#define APP_CURRENT_OFFSET_NOMINAL      (2048U)   /* 标称零偏，后续再实测标定 */
#define APP_CURRENT_CALIB_SAMPLES       (1024U)   /* 20 kHz 下约 51 ms */
#define APP_CURRENT_CALIB_TIMEOUT_MS    (200U)
#define APP_CURRENT_OFFSET_TOL_V        (0.30f)   /* 零偏相对 1.65 V 的允许偏差 */

/* V_BUS 分压：上端 100 kΩ，下端 4.7 kΩ。 */
#define APP_VBUS_DIV_HIGH_OHM           (100000.0f)
#define APP_VBUS_DIV_LOW_OHM            (4700.0f)

/*
 * 编码器默认值沿用旧 ABZ 例程。用于闭环前要对照电机铭牌/实测确认。
 */
#define APP_ENCODER_LINES               (1024U)
#define APP_ENCODER_COUNTS_PER_REV      (APP_ENCODER_LINES * 4U)
#define APP_MOTOR_POLE_PAIRS            (7U)
#define APP_ENCODER_DIR                 (+1)     /* +1 或 -1；实测转向后再确定 */

#define APP_OPENLOOP_TEST               1       /* 开环测试标志 */
#endif

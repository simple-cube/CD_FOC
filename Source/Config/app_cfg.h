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
#define APP_ENCODER_DIR                 (-1)     /* +1 或 -1；实测转向后再确定 */
#define APP_ENCODER_ZERO_RAW            (199976UL)    /* 电角度零位，标定成功后填入这里 */

#define APP_OPENLOOP_TEST               0       /* 开环测试标志 */

/*
 * 编码器零位标定测试开关。
 * 置 1 前必须把 APP_OPENLOOP_TEST 改成 0；标定成功结果存于 g_encoder_zero_raw。
 */
#define APP_ENCODER_ALIGN_TEST          0
#define APP_ALIGN_VD_V                  (0.5f)   /* 对齐用 d 轴电压，先小后大 */
#define APP_ALIGN_SETTLE_MS             (1500U)   /* 给转子吸合的时间 */
#define APP_ALIGN_TIMEOUT_MS            (5000U)  /* 整个标定最长等待时间 */
#define APP_ALIGN_CURRENT_LIMIT_A       (1.5f)   /* 标定过程相电流软件保护 */
#define APP_ALIGN_VBUS_MIN_V            (10.0f)  /* 母线低于此值不标定 */

#define APP_MODE_CURRENT            1U
#define APP_MODE_SPEED              2U
#define APP_WORK_MODE               APP_MODE_SPEED
#define APP_IQ_REF_A                (0.7f)
#define APP_SPEED_REF_M_RAD_S       (80.0f)

#if (APP_ENCODER_ALIGN_TEST != 0) && (APP_OPENLOOP_TEST != 0)
#error "APP_ENCODER_ALIGN_TEST and APP_OPENLOOP_TEST cannot both be enabled"
#endif
#endif

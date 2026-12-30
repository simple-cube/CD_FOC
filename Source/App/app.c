#include "App/app.h"
#include "App/app_align.h"
#include "App/app_wave.h"
#include "App/curr_loop.h"
#include "BSP/bsp_adc.h"
#include "BSP/bsp_cordic.h"
#include "BSP/bsp_gpio.h"
#include "BSP/bsp_pwm.h"
#include "BSP/bsp_tick.h"
#include "Config/app_cfg.h"
#include "Drivers/afe.h"
#include "MotorCtrl/mc_types.h"

volatile uint8_t g_app_init_ok = 0U;
volatile uint8_t g_app_fault_code = APP_FAULT_NONE;

void app_init(void)
{
    g_app_init_ok = 0U;
    g_app_fault_code = APP_FAULT_NONE;
    curr_loop_init();
    afe_init();
    if (bsp_cordic_init() == false)
    {
        g_app_fault_code = APP_FAULT_CORDIC;
        return;
    }
    bsp_pwm_init();

    /* U25 的硬件故障锁存要靠 CLR 拉低来清除；此时 PWM 还没启动。 */
    bsp_gpio_hw_latch_clear();

    /* 释放 CLR 后若 ERROR（PD2）仍为高，说明故障锁存没有被清掉。 */
    if (bsp_gpio_hw_fault_is_latched())
    {
        g_app_fault_code = APP_FAULT_HW_LATCHED;
        return;
    }

    if (bsp_adc_calibrate() == false)
    {
        g_app_fault_code = APP_FAULT_ADC_CALIB;
        return;
    }

    /* 三相占空比相等时线电压为零；首次调试可以不接电机动力电。 */
    bsp_pwm_start();

    /* 在 50% 零矢量下累计零电流样本，完成零偏标定。 */
    afe_calib_start(APP_CURRENT_CALIB_SAMPLES);
    if (bsp_adc_start() == false)
    {
        bsp_pwm_stop();
        g_app_fault_code = APP_FAULT_ADC_START;
        return;
    }

    {
        uint32_t t_start = bsp_tick_ms();

        while ((g_afe_calib_state == (uint8_t)AFE_CALIB_RUNNING)
               && ((bsp_tick_ms() - t_start) < APP_CURRENT_CALIB_TIMEOUT_MS))
        {
        }
    }

    if (g_afe_calib_state == (uint8_t)AFE_CALIB_FAILED)
    {
        bsp_pwm_stop();
        g_app_fault_code = APP_FAULT_AFE_OFFSET_RANGE;
        return;
    }
    if (g_afe_calib_state != (uint8_t)AFE_CALIB_DONE)
    {
        bsp_pwm_stop();
        g_app_fault_code = APP_FAULT_AFE_CALIB_TIMEOUT;
        return;
    }

    g_app_init_ok = 1U;
#if !APP_OPENLOOP_TEST && !APP_ENCODER_ALIGN_TEST
#if (APP_WORK_MODE == APP_MODE_CURRENT)
    curr_loop_start_current(APP_IQ_REF_A);
#elif (APP_WORK_MODE == APP_MODE_SPEED)
    curr_loop_start_speed(APP_SPEED_REF_M_RAD_S);
#else
#error "Unsupported APP_WORK_MODE"
#endif
#endif
#if APP_ENCODER_ALIGN_TEST
    {
        uint32_t zero_raw = 0U;
        (void)app_encoder_zero_calibrate(APP_ALIGN_VD_V,
                                          APP_ALIGN_SETTLE_MS,
                                          APP_ALIGN_TIMEOUT_MS,
                                          &zero_raw);
    }
#endif
}

void app_loop(void)
{
    /* 硬件比较器任何时候都可能把 SD 拉低；软件也要停掉定时器输出。 */
    if ((g_app_init_ok != 0U) && (g_app_fault_code == APP_FAULT_NONE)
        && bsp_gpio_hw_fault_is_latched())
    {
        bsp_pwm_stop();
        g_app_fault_code = APP_FAULT_HW_TRIP_RUNTIME;
    }

    /* 电流环检测到过流、欠压、编码器或 sin/cos 异常时，立即停掉 PWM。 */
    if ((g_app_init_ok != 0U) && (g_app_fault_code == APP_FAULT_NONE)
        && (curr_loop_get_fault_flags() != MC_FAULT_NONE))
    {
        bsp_pwm_stop();
        g_app_fault_code = APP_FAULT_CURRENT_LOOP;
    }

    app_wave_task();
}

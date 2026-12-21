#include "App/app.h"

#include "App/curr_loop.h"
#include "BSP/bsp_adc.h"
#include "BSP/bsp_enc_abz.h"
#include "BSP/bsp_gpio.h"
#include "BSP/bsp_pwm.h"

volatile uint8_t g_app_init_ok = 0U;
volatile uint8_t g_app_fault_code = APP_FAULT_NONE;

void app_init(void)
{
    g_app_init_ok = 0U;
    g_app_fault_code = APP_FAULT_NONE;
    curr_loop_init();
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

    if (bsp_enc_abz_start() == false)
    {
        g_app_fault_code = APP_FAULT_ENC_START;
        return;
    }

    /* 三相占空比相等时线电压为零；首次调试可以不接电机动力电。 */
    bsp_pwm_start();

    if (bsp_adc_start() == false)
    {
        bsp_pwm_stop();
        g_app_fault_code = APP_FAULT_ADC_START;
        return;
    }

    g_app_init_ok = 1U;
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
}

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

    /* U25 holds a hardware trip until CLR is pulsed low. PWM is still off. */
    bsp_gpio_hw_latch_clear();

    /* ERROR (PD2) high after releasing CLR means the latch is still set. */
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

    /* Equal phase duties -> zero line-to-line voltage. Motor power can stay off. */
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
    /* Hardware comparator can pull SD low at any time; stop the timer too. */
    if ((g_app_init_ok != 0U) && (g_app_fault_code == APP_FAULT_NONE)
        && bsp_gpio_hw_fault_is_latched())
    {
        bsp_pwm_stop();
        g_app_fault_code = APP_FAULT_HW_TRIP_RUNTIME;
    }
}

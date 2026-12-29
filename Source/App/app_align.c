#include "App/app_align.h"

#include "App/app.h"
#include "App/curr_loop.h"
#include "BSP/bsp_gpio.h"
#include "BSP/bsp_pwm.h"
#include "BSP/bsp_tick.h"
#include "Config/app_cfg.h"
#include "Drivers/enc.h"
#include "MotorCtrl/foc/foc_math.h"
#include "MotorCtrl/foc/foc_svpwm.h"

#include <math.h>

#define APP_ALIGN_SAMPLE_INTERVAL_MS    (5U)
#define APP_ALIGN_STABLE_SAMPLES        (16U)

volatile uint8_t g_app_align_result = (uint8_t)APP_ALIGN_OK;
volatile uint32_t g_app_align_zero_raw = 0U;

/* 两个 raw 之间最短的环形差值，避免 0 与 per-1 回绕附近误判。 */
static int32_t app_align_delta(uint32_t raw,
                               uint32_t reference,
                               uint32_t counts)
{
    int32_t delta = (int32_t)raw - (int32_t)reference;
    int32_t half = (int32_t)(counts >> 1U);

    if (delta > half)
    {
        delta -= (int32_t)counts;
    }
    else if (delta < -half)
    {
        delta += (int32_t)counts;
    }
    return delta;
}

static bool app_align_current_ok(void)
{
    return (fabsf(g_ia_a) <= APP_ALIGN_CURRENT_LIMIT_A)
        && (fabsf(g_ib_a) <= APP_ALIGN_CURRENT_LIMIT_A)
        && (fabsf(g_ic_a) <= APP_ALIGN_CURRENT_LIMIT_A);
}

app_align_result_e app_encoder_zero_calibrate(float vd_v,
                                              uint32_t settle_ms,
                                              uint32_t timeout_ms,
                                              uint32_t *zero_raw_out)
{
    app_align_result_e result = APP_ALIGN_ERR_PRECONDITION;
    uint32_t counts;
    uint32_t start_ms;
    uint32_t now_ms;
    uint32_t last_sample_ms;
    uint32_t raw_reference = 0U;
    uint32_t raw_sample;
    uint32_t sample_count = 0U;
    uint32_t zero_raw = 0U;
    int32_t tolerance;
    int32_t delta;
    int32_t sum_delta = 0;
    int32_t zero_raw_signed;
    float v_alpha;
    float v_beta;
    float duty[3];
    bool voltage_applied = false;

    if ((zero_raw_out == 0) || (!(vd_v > 0.0f)) || (timeout_ms <= settle_ms))
    {
        result = APP_ALIGN_ERR_PARAM;
        goto finish;
    }

    if ((g_app_init_ok == 0U) || (g_app_fault_code != APP_FAULT_NONE)
        || (bsp_pwm_is_started() == false))
    {
        result = APP_ALIGN_ERR_PRECONDITION;
        goto finish;
    }
    if (!(g_vbus_v > APP_ALIGN_VBUS_MIN_V))
    {
        result = APP_ALIGN_ERR_PRECONDITION;
        goto finish;
    }
    if (g_encoder_weak_field != 0U)
    {
        result = APP_ALIGN_ERR_WEAK_FIELD;
        goto finish;
    }
    if (g_encoder_ok == 0U)
    {
        result = APP_ALIGN_ERR_ENCODER;
        goto finish;
    }

    counts = enc_counts_per_rev();
    if (counts == 0U)
    {
        result = APP_ALIGN_ERR_PRECONDITION;
        goto finish;
    }
    tolerance = (int32_t)(counts / 4096U);
    if (tolerance < 1)
    {
        tolerance = 1;
    }

    /* 电角度 0 时只给 d 轴电压：v_alpha=vd_v，v_beta=0。 */
    foc_inv_park(0.0f, vd_v, 0.0f, 1.0f, &v_alpha, &v_beta);
    foc_svpwm(v_alpha, v_beta, g_vbus_v, duty);
    bsp_pwm_set_duty(duty[0], duty[1], duty[2]);
    voltage_applied = true;

    start_ms = bsp_tick_ms();

    /* 给定电压后先等转子吸合、稳定。 */
    for (;;)
    {
        now_ms = bsp_tick_ms();
        if ((uint32_t)(now_ms - start_ms) >= settle_ms)
        {
            break;
        }
        if (bsp_gpio_hw_fault_is_latched())
        {
            g_app_fault_code = APP_FAULT_HW_TRIP_RUNTIME;
            result = APP_ALIGN_ERR_HW_FAULT;
            goto finish;
        }
        if (g_encoder_ok == 0U)
        {
            result = APP_ALIGN_ERR_ENCODER;
            goto finish;
        }
        if (g_encoder_weak_field != 0U)
        {
            result = APP_ALIGN_ERR_WEAK_FIELD;
            goto finish;
        }
        if (!app_align_current_ok())
        {
            result = APP_ALIGN_ERR_OVERCURRENT;
            goto finish;
        }
    }

    /* 连续采 raw，如果中途跳动就重新开始计数，直到连续稳定或超时。 */
    last_sample_ms = bsp_tick_ms();
    for (;;)
    {
        now_ms = bsp_tick_ms();
        if ((uint32_t)(now_ms - start_ms) > timeout_ms)
        {
            result = APP_ALIGN_ERR_TIMEOUT;
            goto finish;
        }
        if (bsp_gpio_hw_fault_is_latched())
        {
            g_app_fault_code = APP_FAULT_HW_TRIP_RUNTIME;
            result = APP_ALIGN_ERR_HW_FAULT;
            goto finish;
        }
        if (g_encoder_ok == 0U)
        {
            result = APP_ALIGN_ERR_ENCODER;
            goto finish;
        }
        if (g_encoder_weak_field != 0U)
        {
            result = APP_ALIGN_ERR_WEAK_FIELD;
            goto finish;
        }
        if (!app_align_current_ok())
        {
            result = APP_ALIGN_ERR_OVERCURRENT;
            goto finish;
        }

        if ((uint32_t)(now_ms - last_sample_ms) >= APP_ALIGN_SAMPLE_INTERVAL_MS)
        {
            last_sample_ms = now_ms;
            raw_sample = g_encoder_raw;

            if (sample_count == 0U)
            {
                raw_reference = raw_sample;
                sum_delta = 0;
                sample_count = 1U;
            }
            else
            {
                delta = app_align_delta(raw_sample, raw_reference, counts);
                if ((delta > tolerance) || (delta < -tolerance))
                {
                    raw_reference = raw_sample;
                    sum_delta = 0;
                    sample_count = 1U;
                }
                else
                {
                    sum_delta += delta;
                    sample_count++;
                    if (sample_count >= APP_ALIGN_STABLE_SAMPLES)
                    {
                        zero_raw_signed = (int32_t)raw_reference
                                          + (sum_delta / (int32_t)sample_count);
                        if (zero_raw_signed < 0)
                        {
                            zero_raw_signed += (int32_t)counts;
                        }
                        else if (zero_raw_signed >= (int32_t)counts)
                        {
                            zero_raw_signed -= (int32_t)counts;
                        }
                        zero_raw = (uint32_t)zero_raw_signed;
                        result = APP_ALIGN_OK;
                        goto finish;
                    }
                }
            }
        }
    }

finish:
    if (voltage_applied == true)
    {
        if ((result == APP_ALIGN_ERR_HW_FAULT)
            || (result == APP_ALIGN_ERR_OVERCURRENT))
        {
            bsp_pwm_stop();
        }
        else
        {
            bsp_pwm_set_duty(APP_PWM_START_DUTY,
                             APP_PWM_START_DUTY,
                             APP_PWM_START_DUTY);
        }
    }

    if (result == APP_ALIGN_OK)
    {
        *zero_raw_out = zero_raw;
        g_app_align_zero_raw = zero_raw;
        curr_loop_set_encoder_zero_raw(zero_raw);
    }
    g_app_align_result = (uint8_t)result;
    return result;
}

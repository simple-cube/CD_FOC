#include "Drivers/afe.h"

#include <math.h>

#include "Config/app_cfg.h"

static uint32_t s_sum[3];
static uint32_t s_count;
static uint32_t s_target;
static float s_offset_raw[3];

volatile uint8_t g_afe_calib_state = (uint8_t)AFE_CALIB_IDLE;
volatile float g_afe_offset_ia_raw = (float)APP_CURRENT_OFFSET_NOMINAL;
volatile float g_afe_offset_ib_raw = (float)APP_CURRENT_OFFSET_NOMINAL;
volatile float g_afe_offset_ic_raw = (float)APP_CURRENT_OFFSET_NOMINAL;

static void afe_set_offset(uint32_t index, float value)
{
    s_offset_raw[index] = value;
}

void afe_init(void)
{
    uint32_t i;

    s_count = 0U;
    s_target = 0U;
    for (i = 0U; i < 3U; i++)
    {
        s_sum[i] = 0U;
        afe_set_offset(i, (float)APP_CURRENT_OFFSET_NOMINAL);
    }
    g_afe_offset_ia_raw = s_offset_raw[0];
    g_afe_offset_ib_raw = s_offset_raw[1];
    g_afe_offset_ic_raw = s_offset_raw[2];
    g_afe_calib_state = (uint8_t)AFE_CALIB_IDLE;
}

void afe_calib_start(uint32_t n_samples)
{
    uint32_t i;

    for (i = 0U; i < 3U; i++)
    {
        s_sum[i] = 0U;
    }
    s_count = 0U;
    s_target = n_samples;
    if (n_samples == 0U)
    {
        g_afe_calib_state = (uint8_t)AFE_CALIB_FAILED;
    }
    else
    {
        g_afe_calib_state = (uint8_t)AFE_CALIB_RUNNING;
    }
}

void afe_calib_feed(const bsp_adc_raw_t *raw)
{
    float mean_raw[3];
    float nominal_v;
    uint32_t i;

    if (g_afe_calib_state != (uint8_t)AFE_CALIB_RUNNING)
    {
        return;
    }

    s_sum[0] += (uint32_t)raw->ia_raw;
    s_sum[1] += (uint32_t)raw->ib_raw;
    s_sum[2] += (uint32_t)raw->ic_raw;
    s_count++;

    if (s_count < s_target)
    {
        return;
    }

    for (i = 0U; i < 3U; i++)
    {
        mean_raw[i] = ((float)s_sum[i] / (float)s_count) + 0.5f;
    }

    nominal_v = APP_ADC_VREF_V * 0.5f;
    for (i = 0U; i < 3U; i++)
    {
        float offset_v = mean_raw[i] * APP_ADC_VREF_V / APP_ADC_FULL_SCALE;
        if (fabsf(offset_v - nominal_v) > APP_CURRENT_OFFSET_TOL_V)
        {
            g_afe_calib_state = (uint8_t)AFE_CALIB_FAILED;
            return;
        }
    }

    for (i = 0U; i < 3U; i++)
    {
        afe_set_offset(i, mean_raw[i]);
    }
    g_afe_offset_ia_raw = s_offset_raw[0];
    g_afe_offset_ib_raw = s_offset_raw[1];
    g_afe_offset_ic_raw = s_offset_raw[2];
    g_afe_calib_state = (uint8_t)AFE_CALIB_DONE;
}

void afe_convert(const bsp_adc_raw_t *raw, float i_abc_a[3], float *vbus_v)
{
    const float amp_per_count =
        (APP_ADC_VREF_V / APP_ADC_FULL_SCALE) / (APP_CURRENT_AMP_GAIN * APP_SHUNT_OHM);
    const float volt_per_count =
        (APP_ADC_VREF_V / APP_ADC_FULL_SCALE)
        * ((APP_VBUS_DIV_HIGH_OHM + APP_VBUS_DIV_LOW_OHM) / APP_VBUS_DIV_LOW_OHM);

    i_abc_a[0] = ((float)raw->ia_raw - s_offset_raw[0]) * amp_per_count;
    i_abc_a[1] = ((float)raw->ib_raw - s_offset_raw[1]) * amp_per_count;
    i_abc_a[2] = ((float)raw->ic_raw - s_offset_raw[2]) * amp_per_count;
    *vbus_v = (float)raw->vbus_raw * volt_per_count;
}

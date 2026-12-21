#include "BSP/bsp_adc.h"

#include "adc.h"

static bsp_adc_callback_t s_callback = 0;

void bsp_adc_set_callback(bsp_adc_callback_t callback)
{
    s_callback = callback;
}

bool bsp_adc_calibrate(void)
{
    return (HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED) == HAL_OK);
}

bool bsp_adc_start(void)
{
    return (HAL_ADCEx_InjectedStart_IT(&hadc2) == HAL_OK);
}

void bsp_adc_read_injected(bsp_adc_raw_t *raw)
{
    raw->ia_raw   = (uint16_t)HAL_ADCEx_InjectedGetValue(&hadc2, ADC_INJECTED_RANK_1);
    raw->ib_raw   = (uint16_t)HAL_ADCEx_InjectedGetValue(&hadc2, ADC_INJECTED_RANK_2);
    raw->ic_raw   = (uint16_t)HAL_ADCEx_InjectedGetValue(&hadc2, ADC_INJECTED_RANK_3);
    raw->vbus_raw = (uint16_t)HAL_ADCEx_InjectedGetValue(&hadc2, ADC_INJECTED_RANK_4);
}

/*
 * HAL entry point stays inside BSP because ADC_HandleTypeDef is a vendor
 * type. It calls the App function registered through bsp_adc_set_callback().
 */
void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if ((hadc->Instance == ADC2) && (s_callback != 0))
    {
        s_callback();
    }
}

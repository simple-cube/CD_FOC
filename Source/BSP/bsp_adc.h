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

/* App registers its ISR body here; BSP does not include App headers. */
void bsp_adc_set_callback(bsp_adc_callback_t callback);

/* Runs the ADC2 single-ended calibration. PWM outputs must still be off. */
bool bsp_adc_calibrate(void);

/* Arms ADC2 injected conversions; TIM8 TRGO2 supplies every start edge. */
bool bsp_adc_start(void);

/* Must be called from the ADC injected end-of-sequence interrupt context. */
void bsp_adc_read_injected(bsp_adc_raw_t *raw);

#endif /* BSP_ADC_H */

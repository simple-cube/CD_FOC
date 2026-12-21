#ifndef CURR_LOOP_H
#define CURR_LOOP_H

#include <stdint.h>

void curr_loop_init(void);

/* Raw values for debugger watch while bringing up the sampling chain. */
extern volatile uint32_t g_loop_isr_count;
extern volatile uint16_t g_adc_ia_raw;
extern volatile uint16_t g_adc_ib_raw;
extern volatile uint16_t g_adc_ic_raw;
extern volatile uint16_t g_adc_vbus_raw;
extern volatile uint16_t g_enc_raw;

#endif /* CURR_LOOP_H */

#include "App/curr_loop.h"

#include "BSP/bsp_adc.h"
#include "BSP/bsp_enc_abz.h"

volatile uint32_t g_loop_isr_count = 0U;
volatile uint16_t g_adc_ia_raw = 0U;
volatile uint16_t g_adc_ib_raw = 0U;
volatile uint16_t g_adc_ic_raw = 0U;
volatile uint16_t g_adc_vbus_raw = 0U;
volatile uint16_t g_enc_raw = 0U;

static void curr_loop_isr(void);

void curr_loop_init(void)
{
    bsp_adc_set_callback(curr_loop_isr);
    g_loop_isr_count = 0U;
    g_adc_ia_raw = 0U;
    g_adc_ib_raw = 0U;
    g_adc_ic_raw = 0U;
    g_adc_vbus_raw = 0U;
    g_enc_raw = 0U;
}

/*
 * Called by the BSP ADC adapter when the injected sequence has finished.
 * First code milestone: copy raw values only. FOC will be added here later.
 */
static void curr_loop_isr(void)
{
    bsp_adc_raw_t raw;

    bsp_adc_read_injected(&raw);
    g_adc_ia_raw = raw.ia_raw;
    g_adc_ib_raw = raw.ib_raw;
    g_adc_ic_raw = raw.ic_raw;
    g_adc_vbus_raw = raw.vbus_raw;
    g_enc_raw = bsp_enc_abz_read();
    g_loop_isr_count++;
}

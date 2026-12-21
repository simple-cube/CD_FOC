#ifndef APP_H
#define APP_H

#include <stdint.h>

#define APP_FAULT_NONE                (0U)
#define APP_FAULT_HW_LATCHED          (1U)   /* PD2 still high after CLR pulse */
#define APP_FAULT_ADC_CALIB           (2U)   /* ADC2 calibration returned error */
#define APP_FAULT_ENC_START           (3U)   /* TIM3 encoder start returned error */
#define APP_FAULT_ADC_START           (4U)   /* injected ADC arm returned error */
#define APP_FAULT_HW_TRIP_RUNTIME     (5U)   /* PD2 went high while running */

void app_init(void);
void app_loop(void);

extern volatile uint8_t g_app_init_ok;
extern volatile uint8_t g_app_fault_code;

#endif /* APP_H */

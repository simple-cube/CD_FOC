#ifndef APP_CFG_H
#define APP_CFG_H

/* TIM8: 170 MHz / (2 * 4250) = 20 kHz, one update per PWM period (RCR = 1). */
#define APP_PWM_ARR                     (4250U)
#define APP_PWM_FREQ_HZ                 (20000U)

/*
 * Three phase currents + Vbus are sampled in every PWM period.
 * Reserve at least (1 - 0.85) * 50 us = 7.5 us around the valley for sampling.
 */
#define APP_PWM_DUTY_MAX                (0.85f)
#define APP_PWM_START_DUTY              (0.50f)   /* all three legs equal: zero line voltage */

/* Board V1.1 analog front end: 5 mOhm shunt, COS722 gain 10, 1.65 V bias. */
#define APP_SHUNT_OHM                   (0.005f)
#define APP_CURRENT_AMP_GAIN            (10.0f)
#define APP_ADC_VREF_V                  (3.3f)
#define APP_ADC_FULL_SCALE              (4096.0f)
#define APP_CURRENT_OFFSET_NOMINAL      (2048U)   /* calibrate the real offset later */

/* V_BUS divider: 100 kOhm high side, 4.7 kOhm low side. */
#define APP_VBUS_DIV_HIGH_OHM           (100000.0f)
#define APP_VBUS_DIV_LOW_OHM            (4700.0f)

/*
 * Encoder defaults come from the original ABZ example. Confirm against the
 * motor nameplate before using the electrical angle for closed-loop control.
 */
#define APP_ENCODER_LINES               (1024U)
#define APP_ENCODER_COUNTS_PER_REV      (APP_ENCODER_LINES * 4U)
#define APP_MOTOR_POLE_PAIRS            (7U)

#endif /* APP_CFG_H */

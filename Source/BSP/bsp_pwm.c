#include "BSP/bsp_pwm.h"

#include "Config/app_cfg.h"
#include "tim.h"

static bool s_is_started = false;

static float bsp_pwm_clamp_duty(float duty)
{
    if (!(duty >= 0.0f))
    {
        duty = 0.0f;
    }
    if (duty > APP_PWM_DUTY_MAX)
    {
        duty = APP_PWM_DUTY_MAX;
    }
    return duty;
}

static void bsp_pwm_write_one(float duty, volatile uint32_t *ccr)
{
    float compare;
    uint32_t count;

    duty = bsp_pwm_clamp_duty(duty);
    compare = (1.0f - duty) * (float)APP_PWM_ARR;
    count = (uint32_t)(compare + 0.5f);
    if (count > APP_PWM_ARR)
    {
        count = APP_PWM_ARR;
    }
    *ccr = count;
}

void bsp_pwm_init(void)
{
    s_is_started = false;

    /*
     * HAL_TIM_PWM_ConfigChannel 已经配好 PWM2、高有效和预装载。
     * 这里先装入 50% 的初值，避免启动瞬间停在 Pulse=0 的状态。
     */
    bsp_pwm_write_one(APP_PWM_START_DUTY, &TIM8->CCR1);
    bsp_pwm_write_one(APP_PWM_START_DUTY, &TIM8->CCR2);
    bsp_pwm_write_one(APP_PWM_START_DUTY, &TIM8->CCR3);

    /* 在使能任何输出之前，先把预装载的比较值搬到生效寄存器。 */
    TIM8->EGR |= TIM_EGR_UG;
    __HAL_TIM_CLEAR_FLAG(&htim8, TIM_FLAG_UPDATE);
}

void bsp_pwm_set_duty(float duty_a, float duty_b, float duty_c)
{
    bsp_pwm_write_one(duty_a, &TIM8->CCR1);
    bsp_pwm_write_one(duty_b, &TIM8->CCR2);
    bsp_pwm_write_one(duty_c, &TIM8->CCR3);
}

void bsp_pwm_start(void)
{
    uint32_t primask;

    if (s_is_started)
    {
        return;
    }

    primask = __get_PRIMASK();
    __disable_irq();

    /*
     * 只使能 CH1～CH3 的引脚输出。CH4 保持 CC4E=0，它的 OC4REF 仍可通过
     * TRGO2 触发 ADC，而 PC9（PWMD）作为普通 GPIO 保持低电平。
     */
    TIM8->CCER |= (TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E);
    __HAL_TIM_MOE_ENABLE(&htim8);
    __HAL_TIM_ENABLE(&htim8);

    if (primask == 0U)
    {
        __enable_irq();
    }
    s_is_started = true;
}

void bsp_pwm_stop(void)
{
    uint32_t primask;

    primask = __get_PRIMASK();
    __disable_irq();

    __HAL_TIM_DISABLE(&htim8);
    __HAL_TIM_MOE_DISABLE(&htim8);
    TIM8->CCER &= ~(TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E);

    if (primask == 0U)
    {
        __enable_irq();
    }
    s_is_started = false;
}

bool bsp_pwm_is_started(void)
{
    return s_is_started;
}

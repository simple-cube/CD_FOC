#include "BSP/bsp_enc_abz.h"

#include "tim.h"

bool bsp_enc_abz_start(void)
{
    return (HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL) == HAL_OK);
}

uint16_t bsp_enc_abz_read(void)
{
    return (uint16_t)__HAL_TIM_GET_COUNTER(&htim3);
}

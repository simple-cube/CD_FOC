#include "BSP/bsp_tick.h"

#include "main.h"

uint32_t bsp_tick_ms(void)
{
    return HAL_GetTick();
}

void bsp_tick_delay_ms(uint32_t delay_ms)
{
    HAL_Delay(delay_ms);
}

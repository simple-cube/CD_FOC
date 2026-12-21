#include "BSP/bsp_gpio.h"

#include "BSP/bsp_board.h"

void bsp_gpio_hw_latch_clear(void)
{
    HAL_GPIO_WritePin(BSP_HW_CLR_PORT, BSP_HW_CLR_PIN, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(BSP_HW_CLR_PORT, BSP_HW_CLR_PIN, GPIO_PIN_SET);
    HAL_Delay(1);
}

bool bsp_gpio_hw_fault_is_latched(void)
{
    return (HAL_GPIO_ReadPin(BSP_HW_ERROR_PORT, BSP_HW_ERROR_PIN) != GPIO_PIN_RESET);
}

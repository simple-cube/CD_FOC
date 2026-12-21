#ifndef BSP_TICK_H
#define BSP_TICK_H

#include <stdint.h>

/* 毫秒节拍，由 SysTick 驱动。 */
uint32_t bsp_tick_ms(void);
void bsp_tick_delay_ms(uint32_t delay_ms);

#endif

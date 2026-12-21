#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>

/* 给 CLR 一个低脉冲再释放；调用前 PRE 必须已经是高电平。 */
void bsp_gpio_hw_latch_clear(void);

/* 读取 U25 硬件故障锁存的 ERROR/Q；高电平表示已锁存并关断。 */
bool bsp_gpio_hw_fault_is_latched(void);

#endif

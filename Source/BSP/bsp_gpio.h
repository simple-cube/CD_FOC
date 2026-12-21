#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>

/* Pulse CLR low, then release it. PRE must already be high. */
void bsp_gpio_hw_latch_clear(void);

/* ERROR/Q from the U25 hardware fault latch. High means latched/shutdown. */
bool bsp_gpio_hw_fault_is_latched(void);

#endif /* BSP_GPIO_H */

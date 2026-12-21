#ifndef BSP_BOARD_H
#define BSP_BOARD_H

/*
 * 开发板 V1.1 的引脚分配。这个头文件只给 BSP 的 .c 文件包含。
 * 上层代码看不到 GPIO 端口、引脚名和 STM32 HAL。
 */
#include "main.h"

#define BSP_HW_PRE_PORT             GPIOA
#define BSP_HW_PRE_PIN              GPIO_PIN_3
#define BSP_HW_PWMD_PORT            GPIOC
#define BSP_HW_PWMD_PIN             GPIO_PIN_9
#define BSP_HW_CLR_PORT             GPIOC
#define BSP_HW_CLR_PIN              GPIO_PIN_12
#define BSP_HW_ERROR_PORT           GPIOD
#define BSP_HW_ERROR_PIN            GPIO_PIN_2

#endif

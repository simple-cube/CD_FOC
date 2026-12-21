#ifndef BSP_BOARD_H
#define BSP_BOARD_H

/*
 * Board V1.1 pin map. This header is only included by BSP .c files.
 * Upper layers never see GPIO port/pin names or the STM32 HAL.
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

#endif /* BSP_BOARD_H */

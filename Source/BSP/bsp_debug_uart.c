#include "BSP/bsp_debug_uart.h"

#include "usart.h"

bool bsp_debug_uart_send(const uint8_t *data,
                         uint16_t length,
                         uint32_t timeout_ms)
{
    if ((data == 0) || (length == 0U))
    {
        return false;
    }

    /* USART2：PB3=TX、PB4=RX、115200 8N1。 */
    return (HAL_UART_Transmit(&huart2,
                              (uint8_t *)data,
                              length,
                              timeout_ms) == HAL_OK);
}

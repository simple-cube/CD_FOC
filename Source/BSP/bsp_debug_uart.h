#ifndef BSP_DEBUG_UART_H
#define BSP_DEBUG_UART_H

#include <stdbool.h>
#include <stdint.h>

/* 通过 USART2+DMA 非阻塞发送调试数据；DMA 忙时本帧返回 false。 */
bool bsp_debug_uart_send(const uint8_t *data,
                         uint16_t length,
                         uint32_t timeout_ms);

#endif /* BSP_DEBUG_UART_H */

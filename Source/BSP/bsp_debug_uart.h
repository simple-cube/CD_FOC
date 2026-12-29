#ifndef BSP_DEBUG_UART_H
#define BSP_DEBUG_UART_H

#include <stdbool.h>
#include <stdint.h>

/* 通过 USART2 阻塞发送调试文本；只应在主循环调用。 */
bool bsp_debug_uart_send(const uint8_t *data,
                         uint16_t length,
                         uint32_t timeout_ms);

#endif /* BSP_DEBUG_UART_H */

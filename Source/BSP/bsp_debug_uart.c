#include "BSP/bsp_debug_uart.h"

#include "usart.h"

#include <string.h>

#define BSP_DEBUG_UART_TX_BUFFER_SIZE   (32U)

/* DMA 发送期间必须保持有效，所以不能直接用调用者栈上的临时数组。 */
static uint8_t s_tx_buffer[BSP_DEBUG_UART_TX_BUFFER_SIZE];
static volatile bool s_tx_busy = false;

bool bsp_debug_uart_send(const uint8_t *data,
                         uint16_t length,
                         uint32_t timeout_ms)
{
    (void)timeout_ms;

    if ((data == 0) || (length == 0U)
        || (length > BSP_DEBUG_UART_TX_BUFFER_SIZE))
    {
        return false;
    }

    /* 上一帧 DMA 还没发完就丢这一帧，避免覆盖正在发送的静态缓冲区。 */
    if ((s_tx_busy != false)
        || (HAL_UART_GetState(&huart2) != HAL_UART_STATE_READY))
    {
        return false;
    }

    (void)memcpy(s_tx_buffer, data, length);
    s_tx_busy = true;

    /* USART2：PB3=TX、PB4=RX、2 Mbit/s 8N1；发送由 DMA 完成。 */
    if (HAL_UART_Transmit_DMA(&huart2, s_tx_buffer, length) != HAL_OK)
    {
        s_tx_busy = false;
        return false;
    }

    return true;
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *uart_handle)
{
    if (uart_handle->Instance == USART2)
    {
        s_tx_busy = false;
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart_handle)
{
    if (uart_handle->Instance == USART2)
    {
        s_tx_busy = false;
    }
}

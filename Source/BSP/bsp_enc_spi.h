#ifndef BSP_ENC_SPI_H
#define BSP_ENC_SPI_H

#include <stdbool.h>
#include <stdint.h>

/*
 * 在已初始化的 SPI1 上执行一次阻塞式全双工收发，
 * 传输期间自动把 PB0（CS）拉低，结束后拉高。
 * 返回 true 表示 HAL 收发成功。
 */
bool bsp_enc_spi_transfer(const uint8_t *tx_data,
                          uint8_t *rx_data,
                          uint16_t length,
                          uint32_t timeout_ms);

#endif /* BSP_ENC_SPI_H */

#include "BSP/bsp_enc_spi.h"

#include "spi.h"

bool bsp_enc_spi_transfer(const uint8_t *tx_data,
                          uint8_t *rx_data,
                          uint16_t length,
                          uint32_t timeout_ms)
{
    HAL_StatusTypeDef status;

    if ((tx_data == 0) || (rx_data == 0) || (length == 0U))
    {
        return false;
    }

    /* VCE2755 的 CS 低有效；由软件片选，SPI1 已是 Mode 3、8 位、MSB。 */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
    status = HAL_SPI_TransmitReceive(&hspi1,
                                     (uint8_t *)tx_data,
                                     rx_data,
                                     length,
                                     timeout_ms);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);

    return (status == HAL_OK);
}

#include "Drivers/enc_vce2755.h"

#include "BSP/bsp_enc_spi.h"
#include "Common/cd_math.h"
#include "Config/app_cfg.h"

#define VCE2755_CMD_READ_ANGLE          (0x83U)
#define VCE2755_FRAME_LEN               (4U)
#define VCE2755_TRANSFER_TIMEOUT_MS     (2U)
#define VCE2755_ANGLE_MASK              (ENC_VCE2755_COUNTS_PER_REV - 1UL)

static uint32_t s_vce2755_spi_error_count = 0U;

bool enc_vce2755_read(enc_vce2755_sample_t *sample)
{
    uint8_t tx[VCE2755_FRAME_LEN] = { VCE2755_CMD_READ_ANGLE, 0x00U, 0x00U, 0x00U };
    uint8_t rx[VCE2755_FRAME_LEN] = { 0U, 0U, 0U, 0U };
    uint32_t raw24;

    if (sample == 0)
    {
        return false;
    }

    if (bsp_enc_spi_transfer(tx,
                             rx,
                             (uint16_t)VCE2755_FRAME_LEN,
                             VCE2755_TRANSFER_TIMEOUT_MS) == false)
    {
        s_vce2755_spi_error_count++;
        return false;
    }

    /* 第 1 字节是发送命令时同时收到的数据，不用；后 3 字节依次为 0x03、0x04、0x05。 */
    raw24 = ((uint32_t)rx[1] << 16)
          | ((uint32_t)rx[2] << 8)
          | (uint32_t)rx[3];

    /* 18 位 ANGLE 位于 24 位数据的 [23:6]，低 6 位是状态和 CRC。 */
    sample->raw18 = (raw24 >> 6) & VCE2755_ANGLE_MASK;
    sample->smf = (uint8_t)((rx[3] >> 5) & 0x01U);
    sample->bte = (uint8_t)((rx[3] >> 4) & 0x01U);
    sample->crc = (uint8_t)(rx[3] & 0x0FU);
    return true;
}

void enc_vce2755_raw_to_angles(uint32_t raw18,
                               uint32_t zero_raw,
                               float *theta_m_rad,
                               float *theta_e_rad)
{
    uint32_t mech_count;
    uint32_t elec_count;
    float rad_per_count;

    if ((theta_m_rad == 0) || (theta_e_rad == 0))
    {
        return;
    }

    rad_per_count = CD_TWO_PI_F / (float)ENC_VCE2755_COUNTS_PER_REV;

    /* 先减零点，保证零点位置角度为 0。 */
    mech_count = ((raw18 & VCE2755_ANGLE_MASK)
                  + ENC_VCE2755_COUNTS_PER_REV
                  - (zero_raw & VCE2755_ANGLE_MASK))
                 & VCE2755_ANGLE_MASK;

    if (APP_ENCODER_DIR < 0)
    {
        mech_count = (ENC_VCE2755_COUNTS_PER_REV - mech_count) & VCE2755_ANGLE_MASK;
    }

    *theta_m_rad = (float)mech_count * rad_per_count;

    elec_count = (mech_count * (uint32_t)APP_MOTOR_POLE_PAIRS) & VCE2755_ANGLE_MASK;
    *theta_e_rad = (float)elec_count * rad_per_count;
}

uint32_t enc_vce2755_spi_error_count(void)
{
    return s_vce2755_spi_error_count;
}

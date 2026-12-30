#include "App/app_wave.h"

#include "App/app.h"
#include "App/curr_loop.h"
#include "BSP/bsp_debug_uart.h"
#include "BSP/bsp_tick.h"

#include <string.h>

#define APP_WAVE_PERIOD_MS      (1U)      /* 1 kHz，单通道 */
#define APP_WAVE_FRAME_LEN      (8U)      /* 1 float + JustFloat 帧尾 */

static uint32_t s_last_tick_ms = 0U;

void app_wave_task(void)
{
    uint32_t now_ms;
    float current_a;
    uint8_t frame[APP_WAVE_FRAME_LEN];
    static const uint8_t justfloat_tail[4] = { 0x00U, 0x00U, 0x80U, 0x7FU };

    if (g_app_init_ok == 0U)
    {
        return;
    }

    now_ms = bsp_tick_ms();
    if ((uint32_t)(now_ms - s_last_tick_ms) < APP_WAVE_PERIOD_MS)
    {
        return;
    }
    s_last_tick_ms = now_ms;

    /*
     * VOFA+ JustFloat：1 个 float32（小端）+ 帧尾 00 00 80 7F。
     * 只发送 A 相电流 g_ia_a，单位 A；提高发送频率以保证采样密度。
     */
    current_a = g_ia_a;

    (void)memcpy(frame, &current_a, sizeof(current_a));
    (void)memcpy(&frame[sizeof(current_a)],
                 justfloat_tail,
                 sizeof(justfloat_tail));

    (void)bsp_debug_uart_send(frame,
                              (uint16_t)APP_WAVE_FRAME_LEN,
                              5U);
}

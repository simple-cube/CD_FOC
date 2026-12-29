#include "App/app_wave.h"

#include "App/app.h"
#include "App/curr_loop.h"
#include "BSP/bsp_debug_uart.h"
#include "BSP/bsp_tick.h"

#include <stdio.h>

#define APP_WAVE_PERIOD_MS      (4U)      /* 250 Hz */

static uint32_t s_last_tick_ms = 0U;

/* 把浮点数换算成整数千分位再格式化，避免启用 printf 浮点库。 */
static void app_wave_format_milli(char *text,
                                  size_t text_size,
                                  float value)
{
    int32_t milli;

    if ((!(value > -100000.0f)) || (!(value < 100000.0f)))
    {
        value = 0.0f;
    }

    milli = (int32_t)(value * 1000.0f
                      + ((value >= 0.0f) ? 0.5f : -0.5f));

    if (milli < 0)
    {
        (void)snprintf(text,
                       text_size,
                       "-%d.%03d",
                       (int)((-milli) / 1000),
                       (int)((-milli) % 1000));
    }
    else
    {
        (void)snprintf(text,
                       text_size,
                       "%d.%03d",
                       (int)(milli / 1000),
                       (int)(milli % 1000));
    }
}

void app_wave_task(void)
{
    uint32_t now_ms;
    char speed_e_text[16];
    char speed_m_text[16];
    char speed_rpm_text[16];
    char line[64];
    int length;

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

    app_wave_format_milli(speed_e_text, sizeof(speed_e_text), g_speed_e_rad_s);
    app_wave_format_milli(speed_m_text, sizeof(speed_m_text), g_speed_m_rad_s);
    app_wave_format_milli(speed_rpm_text, sizeof(speed_rpm_text), g_speed_rpm);

    /* VOFA+ FireWater：一行一帧，逗号分通道，换行结束。 */
    length = snprintf(line,
                      sizeof(line),
                      "%s,%s,%s\r\n",
                      speed_e_text,
                      speed_m_text,
                      speed_rpm_text);

    if ((length > 0) && ((unsigned int)length < (unsigned int)sizeof(line)))
    {
        (void)bsp_debug_uart_send((const uint8_t *)line,
                                  (uint16_t)length,
                                  5U);
    }
}

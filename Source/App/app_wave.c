#include "App/app_wave.h"

#include "App/app.h"
#include "BSP/bsp_debug_uart.h"
#include "BSP/bsp_tick.h"
#include "MotorCtrl/mc_core.h"

#include <stdio.h>

#define APP_WAVE_PERIOD_MS      (4U)      /* 250 Hz */

static uint32_t s_last_tick_ms = 0U;

/* 在另一个 .c 中定义，仅用于读取给定和反馈；不在中断里发送。 */
extern mc_t g_mc;

/* 把浮点电流换算成整数毫安再格式化，避免启用 printf 浮点库。 */
static void app_wave_format_milli(char *text,
                                  size_t text_size,
                                  float value_a)
{
    int32_t milli_a;

    if ((!(value_a > -100.0f)) || (!(value_a < 100.0f)))
    {
        value_a = 0.0f;
    }

    milli_a = (int32_t)(value_a * 1000.0f
                        + ((value_a >= 0.0f) ? 0.5f : -0.5f));

    if (milli_a < 0)
    {
        (void)snprintf(text,
                       text_size,
                       "-%d.%03d",
                       (int)((-milli_a) / 1000),
                       (int)((-milli_a) % 1000));
    }
    else
    {
        (void)snprintf(text,
                       text_size,
                       "%d.%03d",
                       (int)(milli_a / 1000),
                       (int)(milli_a % 1000));
    }
}

void app_wave_task(void)
{
    uint32_t now_ms;
    char iq_ref_text[16];
    char iq_text[16];
    char line[40];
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

    app_wave_format_milli(iq_ref_text, sizeof(iq_ref_text), g_mc.iq_ref_a);
    app_wave_format_milli(iq_text, sizeof(iq_text), g_mc.iq_a);

    /* VOFA+ FireWater：一行一帧，逗号分通道，换行结束。 */
    length = snprintf(line,
                      sizeof(line),
                      "%s,%s\r\n",
                      iq_ref_text,
                      iq_text);

    if ((length > 0) && ((unsigned int)length < (unsigned int)sizeof(line)))
    {
        (void)bsp_debug_uart_send((const uint8_t *)line,
                                  (uint16_t)length,
                                  5U);
    }
}

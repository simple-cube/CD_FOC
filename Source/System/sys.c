#include "System/sys.h"

#include "App/app.h"
#include "BSP/bsp_mcu.h"

void sys_init(void)
{
    /* 底层 MCU 初始化属于 BSP，System 只决定装配顺序。 */
    bsp_mcu_init();
    app_init();
}

void sys_run(void)
{
    for (;;)
    {
        app_loop();
    }
}

#include "System/sys.h"

#include "App/app.h"
#include "BSP/bsp_mcu.h"

void sys_init(void)
{
    /* Low-level MCU setup belongs to the BSP; System only decides the order. */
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

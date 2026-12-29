#ifndef APP_WAVE_H
#define APP_WAVE_H

/* 主循环低频运行：向 VOFA+ 发送 iq_ref_a、iq_a 两个通道。 */
void app_wave_task(void);

#endif /* APP_WAVE_H */

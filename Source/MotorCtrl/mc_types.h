#ifndef MC_TYPES_H
#define MC_TYPES_H
#include <stdint.h>
/*错误码*/
#define MC_FAULT_NONE            0
#define MC_FAULT_VBUS            (1U << 0)   /* 1 */
#define MC_FAULT_OVERCURRENT     (1U << 1)   /* 2 */
#define MC_FAULT_INVALID_INPUT   (1U << 2)   /* 4 */
/*运行模式*/
#define MC_MODE_DISABLED   0
#define MC_MODE_CURRENT    1

typedef struct{
    float i_abc_a[3];
    float vbus_v;
    float sin_theta;
    float cos_theta;
    uint8_t encoder_ok;
    uint8_t encoder_weak_field;   
} mc_input_t;         //输入：三相电流、母线电压、角度正弦余弦

typedef struct{
    float duty_abc_a[3];
    uint8_t fault_flags;
} mc_output_t;        //输出：三相占空比和故障标志

typedef struct{
    float ts_s;       //采样周期，单位 s
    float i_max_a;    //最大电流，单位 A 
    float mod_max;    //最大调制比(相对vbus/√3的电压比例)
    float kp_i;       //比例增益
    float ki_i;       //积分增益
    float kaw_i;      //反算抗饱和增益，通常设置为 Ki/Kp
    float i_trip_a;   //过流保护阈值，单位 A
    float vbus_min_v; //欠压保护阈值，单位 V
    float vbus_max_v; //过压保护阈值，单位 V
} mc_params_t;

#endif /* MC_TYPES_H */
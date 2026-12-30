#ifndef MC_TYPES_H
#define MC_TYPES_H
#include <stdbool.h>
#include <stdint.h>
/*错误码*/
#define MC_FAULT_NONE            0
#define MC_FAULT_VBUS            (1U << 0)   /* 1 */
#define MC_FAULT_OVERCURRENT     (1U << 1)   /* 2 */
#define MC_FAULT_INVALID_INPUT   (1U << 2)   /* 4 */
/*运行模式*/
#define MC_MODE_DISABLED    0U
#define MC_MODE_CURRENT     1U
#define MC_MODE_SPEED       2U
#define MC_MODE_POSITION    3U
#define MC_MODE_MIT         4U

typedef struct{
    float i_abc_a[3];
    float vbus_v;
    uint32_t enc_m_raw;
    uint8_t enc_m_bits;
    bool is_enc_m_ok;
    bool is_enc_m_weak_field;
    float enc_age_s;      // 读数距本拍的时间 [s]
} mc_input_t;         // 输入：三相电流、母线电压、电机侧编码器原始读数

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
    float pll_bw_rad_s;  // 编码器 PLL 带宽 ωn [rad/s]
    float enc_m_dir;      // 编码器方向：+1 或 -1
    uint32_t enc_m_zero_raw; // 电角度零位对应的编码器原始值
    uint8_t pole_pairs;  // 电机极对数
    float spd_kp_a_rad_s;
    float spd_ki_a_rad_s2;
    float spd_i_max_a;
} mc_params_t;

#endif /* MC_TYPES_H */

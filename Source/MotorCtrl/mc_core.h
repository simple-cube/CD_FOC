#ifndef MC_CORE_H
#define MC_CORE_H
#include "MotorCtrl/mc_types.h"
#include "MotorCtrl/foc/foc_pi.h"
#include "MotorCtrl/observer/obs_pll.h"

typedef struct {
    mc_params_t params;        // 拷贝一份参数
    uint8_t mode;              // MC_MODE_DISABLED / MC_MODE_CURRENT
    foc_pi_t pi_d;             // d 轴 PI 实例
    foc_pi_t pi_q;             // q 轴 PI 实例
    float id_ref_a;            // d轴电流给定参考
    float iq_ref_a;            // q轴电流给定参考
    float i_alpha_a;           // Clarke 反馈
    float i_beta_a;
    float id_a;                // Park 反馈
    float iq_a;
    float vd_v;                // d 轴 PI 输出
    float vq_v;                // q 轴 PI 输出
    float v_alpha_v;           // 反 Park 后的静止轴电压
    float v_beta_v;
    uint8_t fault_flags;       // 错误标志
    uint8_t is_initialized;    // 初始化标志
    obs_pll_t pll;             // 机械角跟踪 PLL
    uint8_t is_enc_m_init;     // 首个有效编码器读数是否已对齐
    uint16_t enc_m_err_cnt;    // 编码器连续无效/异常计数
    float vbus_v;              // 本拍母线电压 [V]
    float theta_m_raw_rad;     // 原始机械角（未减零点/加方向）
    float theta_m_rad;         // 机械角，已减零点并应用方向
    float theta_e_rad;         // 电角度 [rad]
    float omega_e_rad_s;       // 电角速度 [rad/s]
    int32_t turns_m;           // 机械圈数
    foc_pi_t pi_speed;         // 速度换PI实例
    float speed_ref_m_rad_s;   // 给定参考速度
} mc_t;


void mc_init(mc_t *self, const mc_params_t *params);
void mc_enable_current(mc_t *self);
void mc_set_current_ref(mc_t *self, float id_ref_a, float iq_ref_a);
void mc_disable(mc_t *self);
void mc_step(mc_t *self, const mc_input_t *in, mc_output_t *out);

void mc_enable_speed(mc_t *self);
void mc_set_speed_ref(mc_t *self,float speed_ref_rad);
void mc_speed_step(mc_t *self);
#endif /* MC_CORE_H */

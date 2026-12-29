#ifndef MC_CORE_H
#define MC_CORE_H
#include "MotorCtrl/mc_types.h"
#include "MotorCtrl/foc/foc_pi.h"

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
    uint8_t fault_flags;       //错误标志
    uint8_t is_initialized;    //初始化标志
} mc_t;


void mc_init(mc_t *self, const mc_params_t *params);
void mc_enable_current(mc_t *self);
void mc_set_current_ref(mc_t *self, float id_ref_a, float iq_ref_a);
void mc_disable(mc_t *self);
void mc_step(mc_t *self, const mc_input_t *in, mc_output_t *out);
#endif /* MC_CORE_H */
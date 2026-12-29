#include "MotorCtrl/foc/foc_pi.h"

/**
 * @brief 初始化 PI 控制器
 * 
 * @param pi 
 * @param kp 
 * @param ki 
 * @param output_min 
 * @param output_max 
 */
void foc_pi_init(foc_pi_t *pi, float kp, float ki, float output_min, float output_max)
{
    pi->kp = kp;
    pi->ki = ki;
    pi->integral = 0.0f;
    pi->ts_s = 0.00005f;// 采样周期，默认 50us
    pi->output_min = output_min;
    pi->output_max = output_max;
    pi->kaw = ki/kp; // 反算抗饱和增益，通常设置为 Ki/Kp
}

/**
 * @brief 执行PI运算（带反算抗积分饱和）
 * 
 * @param pi     控制器实例
 * @param error  控制误差
 * @return float 
 */
float foc_pi_update(foc_pi_t *pi, float error)
{
    float p = pi->kp * error;
    float u_pre = p + pi->integral;
    // 限幅
    float u_sat;
    if(u_pre > pi->output_max)
        u_sat = pi->output_max;
    else if(u_pre < pi->output_min)
        u_sat = pi->output_min;
    else
        u_sat = u_pre;
    // 反算修正积分，Kaw 就是你的反馈增益
    pi->integral += (pi->ki * error + pi->kaw * (u_sat - u_pre)) * pi->ts_s;
    return u_sat;
}


void foc_pi_reset(foc_pi_t *pi)
{
    pi->integral = 0.0f;
}

void foc_pi_limit(foc_pi_t *pi, float output_min, float output_max)
{
    pi->output_min = output_min;
    pi->output_max = output_max;
}

/**
 * @brief 设置 PI 控制器的增益,反算饱和增益默认为 Ki/Kp
 *        退饱和平滑响应快
 * @param pi 
 * @param kp 
 * @param ki 
 */
void foc_pi_set_gains(foc_pi_t *pi, float kp, float ki)
{
    pi->kp = kp;
    pi->ki = ki;
    pi->kaw = ki / kp; // 反算抗饱和增益，通常设置为 Ki/Kp
}
/**
 * @brief 修改反算抗饱和增益
 * 
 */
void foc_pi_set_kaw(foc_pi_t *pi, float kaw)
{
    pi->kaw = kaw;
}
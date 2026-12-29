#ifndef FOC_PI_H
#define FOC_PI_H

typedef struct {
    float kp;               //比例增益
    float ki;               //积分增益
    float integral;         //积分累积值
    float output_min;       //输出下限
    float output_max;       //输出上限
    float kaw;              //反算抗饱和增益
    float ts_s;             //采样周期
} foc_pi_t;

void foc_pi_init(foc_pi_t *pi, float kp, float ki, float output_min, float output_max);
float foc_pi_update(foc_pi_t *pi, float error);
void foc_pi_reset(foc_pi_t *pi);
void foc_pi_limit(foc_pi_t *pi, float output_min, float output_max);
void foc_pi_set_gains(foc_pi_t *pi, float kp, float ki);
void foc_pi_set_kaw(foc_pi_t *pi, float kaw);

#endif /* FOC_PI_H */
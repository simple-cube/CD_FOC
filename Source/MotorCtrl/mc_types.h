#ifndef MC_TYPES_H
#define MC_TYPES_H

typedef struct{
    float i_abc[3];
    float vbus_v;
    float sin_theta;
    float cos_theta;
} mc_input_t;

typedef struct{
    float duty_abc[3];
    float fault_flags;
} mc_output_t;

typedef struct{
    float ts_t;
    float i_max;
    float mod_max;
    float kp_i;
    float ki_i;
    float kaw_i;
} mc_params_t;

#endif /* MC_TYPES_H */
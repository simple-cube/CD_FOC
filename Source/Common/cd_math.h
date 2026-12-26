#ifndef CD_MATH_H
#define CD_MATH_H

#define CD_PI_F                    (3.14159265f)
#define CD_TWO_PI_F                (6.28318531f)
#define CD_INV_SQRT3_F             (0.57735027f)
#define CD_SQRT3_2_F               (0.86602540f)
#define CD_SQRT3_F                 (1.73205081f)
static inline float cd_clampf(float value, float min_value, float max_value)
{
    if (value < min_value)
    {
        return min_value;
    }
    if (value > max_value)
    {
        return max_value;
    }
    return value;
}

#endif

#ifndef XSL_MATH_H
#define XSL_MATH_H

#define XSL_PI_F                    (3.14159265f)
#define XSL_TWO_PI_F                (6.28318531f)
#define XSL_INV_SQRT3_F             (0.57735027f)
#define XSL_SQRT3_2_F               (0.86602540f)
#define XSL_SQRT3_F                 (1.73205081f)
static inline float xsl_clampf(float value, float min_value, float max_value)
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

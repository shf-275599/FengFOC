#include "Feng_Math.h"
#include <math.h>

/**
 * @brief 克拉克变换
 * @param u_a 输入的 a 相电流
 * @param u_b 输入的 b 相电流
 * @param u_c 输入的 c 相电流
 * @param alpha 输出的 alpha 轴分量
 * @param beta 输出的 beta 轴分量
 */
void Clark(float u_a, float u_b, float u_c, float *alpha, float *beta)
{
#if 1 // 等幅值克拉克变换
    *alpha = u_a;
    *beta = (u_b - u_c) / Value_SQRT3;
#else // 等功率克拉克变换
    *alpha = 1.5f * u_a;
    *beta = 1.5f * ((u_b - u_c) / Value_SQRT3);
#endif
}

/**
 * @brief 克拉克逆变换
 * @param alpha 输入的 alpha 轴分量
 * @param beta 输入的 beta 轴分量
 * @param u_a 输出的 a 相分量
 * @param u_b 输出的 b 相分量
 * @param u_c 输出的 c 相分量
 */
void InverseClark(float alpha, float beta, float *u_a, float *u_b, float *u_c)
{
    *u_a = alpha;
    *u_b = -0.5f * alpha + (Value_SQRT3 / 2.0f) * beta;
    *u_c = -0.5f * alpha - (Value_SQRT3 / 2.0f) * beta;
}

/**
 * @brief 帕克变换
 * @param u_alpha 输入的 alpha 轴分量
 * @param u_beta 输入的 beta 轴分量
 * @param sine 输入的正弦值
 * @param cosine 输入的余弦值
 * @param u_d 输出的 d 轴分量
 * @param u_q 输出的 q 轴分量
 */
void Park(float u_alpha, float u_beta, float sine, float cosine, float *u_d, float *u_q)
{
    *u_d = u_alpha * cosine + u_beta * sine;
    *u_q = -u_alpha * sine + u_beta * cosine;
}

/**
 * @brief 帕克逆变换
 * @param u_d 输入的 d 轴分量
 * @param u_q 输入的 q 轴分量
 * @param sine 输入的正弦值
 * @param cosine 输入的余弦值
 * @param u_alpha 输出的 alpha 轴分量
 * @param u_beta 输出的 beta 轴分量
 */
void InversePark(float u_d, float u_q, float sine, float cosine, float *u_alpha, float *u_beta)
{
    *u_alpha = u_d * cosine - u_q * sine;
    *u_beta = u_d * sine + u_q * cosine;
}

/**
 * @brief 同时计算角度的正弦和余弦值
 * @param theta 输入的电角度，单位 rad
 * @param sine 输出的正弦值
 * @param cosine 输出的余弦值
 * @note 同一角度每帧只调用一次，帕克/帕克逆变换等复用其结果，避免重复计算
 */
void FastSinCos(float theta, float *sine, float *cosine)
{
    *sine = sinf(theta);
    *cosine = cosf(theta);
}

float Value_Sin(float theta)
{
    return sinf(theta);
}

float Value_Cos(float theta)
{
    return cosf(theta);
}

float Value_Tan(float theta)
{
    return tanf(theta);
}

float Value_Atan2(float y, float x)
{
    return atan2f(y, x);
}

/**
 * @brief   将角度归一化到 [0, 2π)
 * @note    用 fmodf 替代逐圈循环：角度异常增大时循环次数与角度成正比，
 *          会拖慢 20kHz 高环（极端值/inf 会死循环锁死 CPU）；fmodf 恒为 O(1)
 */
float Value_Normalize(float angle)
{
    angle = fmodf(angle, Value_2PI);
    if (angle < 0.0f)
    {
        angle += Value_2PI;
    }
    return angle;
}

void Value_Rad_Integral(float Input, float Last_in, float T, float *Output)
{
    *Output += (Input + Last_in) * (T / 2.0f);
    *Output = Value_Normalize(*Output);
}

void Value_Limit(float *val, float max, float min)
{
    if (*val > max)
        *val = max;
    if (*val < min)
        *val = min;
}

void Value_Vector_Limit(float *u_alpha, float *u_beta, float max)
{
    /* 矢量模长超上限时等比例缩放，保角度截幅 */
    /* if (mag > max) => max : mag = k, u_α' : u_α = k */
    /* => u_α' = u_α * (max / mag) */
    /* => 限幅后 √(u_α'^2 + u_β'^2) = max，矢量角不变 */
    float mag = sqrtf((*u_alpha) * (*u_alpha) + (*u_beta) * (*u_beta));
    if (mag > max)
    {
        float scale = max / mag; // 缩放比例
        *u_alpha *= scale;
        *u_beta *= scale;
    }
}

int8_t Value_Set(int8_t val, int8_t max, int8_t min)
{
    if (val > max)
        return 0;
    if (val < min)
        return 0;
    return val;
}

void Value_Correct(float *angle, float error)
{
    if (error >= Value_PI)
    {
        *angle -= Value_2PI;
    }
    if (error <= -Value_PI)
    {
        *angle += Value_2PI;
    }
}

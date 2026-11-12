#include "foc_math.h"
#include <math.h>

/**
 * @brief 克拉克变换
 * @param alpha 输出的 alpha 轴分量
 * @param beta 输出的 beta 轴分量
 * @param Ia 输入的 a 相电流
 * @param Ib 输入的 b 相电流
 * @param Ic 输入的 c 相电流
 */
void FOC_Clark(float *alpha, float *beta, float Ia, float Ib, float Ic)
{
#if 1 // 等幅值克拉克变换
    *alpha = Ia;
    *beta = (Ib - Ic) / FOC_SQRT3;
#else
    *alpha = 1.5f * Ia;
    *beta = 1.5f * ((Ib - Ic) / FOC_SQRT3);
#endif
}

/**
 * @brief 克拉克逆变换
 * @param a 输出的 a 相电流
 * @param b 输出的 b 相相电流
 * @param c 输出的 c 相相电流
 * @param alpha 输入的 alpha 轴分量
 * @param beta 输入的 beta 轴分量
 */
void FOC_InverseClark(float *a, float *b, float *c, float alpha, float beta)
{
    *a = alpha;
    *b = -0.5f * alpha + (FOC_SQRT3 / 2.0f) * beta;
    *c = -0.5f * alpha - (FOC_SQRT3 / 2.0f) * beta;
}

/**
 * @brief 帕克变换
 * @param d 输出的 d 轴分量
 * @param q 输出的 q 轴分量
 * @param alpha 输入的 alpha 轴分量
 * @param beta 输入的 beta 轴分量
 * @param sine 输入的正弦值
 * @param cosine 输入的余弦值
 */
void FOC_Park(float *d, float *q, float alpha, float beta, float sine, float cosine)
{
    *d = alpha * cosine + beta * sine;
    *q = -alpha * sine + beta * cosine;
}

/**
 * @brief 帕克逆变换
 * @param alpha 输出的 alpha 轴分量
 * @param beta 输出的 beta 轴分量
 * @param d 输入的 d 轴分量
 * @param q 输入的 q 轴分量
 * @param sine 输入的正弦值
 * @param cosine 输入的余弦值
 */
void FOC_InversePark(float *alpha, float *beta, float d, float q, float sine, float cosine)
{
    *alpha = d * cosine - q * sine;
    *beta = d * sine + q * cosine;
}

/**
 * @brief 同时计算角度的正弦和余弦值
 * @param theta 输入的电角度，单位 rad
 * @param sine 输出的正弦值
 * @param cosine 输出的余弦值
 * @note 同一角度每帧只调用一次，帕克/帕克逆变换等复用其结果，避免重复计算
 */
void FOC_SinCos(float theta, float *sine, float *cosine)
{
    *sine = sinf(theta);
    *cosine = cosf(theta);
}
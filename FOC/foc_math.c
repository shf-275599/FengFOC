#include "foc_math.h"
#include <math.h>

/**
 * @brief 克拉克变换
 * @param alpha 输出的alpha轴分量
 * @param beta 输出的beta轴分量
 * @param Ia 输入的a相电流
 * @param Ib 输入的b相电流
 * @param Ic 输入的c相电流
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
 * @param a 输出的a相电流
 * @param b 输出的b相电流
 * @param c 输出的c相电流
 * @param alpha 输入的alpha轴分量
 * @param beta 输入的beta轴分量
 */
void FOC_InverseClark(float *a, float *b, float *c, float alpha, float beta)
{
    *a = alpha;
    *b = -0.5f * alpha + (FOC_SQRT3 / 2.0f) * beta;
    *c = -0.5f * alpha - (FOC_SQRT3 / 2.0f) * beta;
}

/**
 * @brief 帕克变换
 * @param d 输出的d轴分量
 * @param q 输出的q轴分量
 * @param alpha 输入的alpha轴分量
 * @param beta 输入的beta轴分量
 * @param theta 输入角度
 */
void FOC_Park(float *d, float *q, float alpha, float beta, float theta)
{
    *d = alpha * cosf(theta) + beta * sinf(theta);
    *q = -alpha * sinf(theta) + beta * cosf(theta);
}

/**
 * @brief 帕克逆变换
 * @param alpha 输出的alpha轴分量
 * @param beta 输出的beta轴分量
 * @param d 输入的d轴分量
 * @param q 输入的q轴分量
 * @param theta 输入角度
 */
void FOC_InversePark(float *alpha, float *beta, float d, float q, float theta)
{
    *alpha = d * cosf(theta) - q * sinf(theta);
    *beta = d * sinf(theta) + q * cosf(theta);
}

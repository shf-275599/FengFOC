#include "foc.h"
#include <math.h>

#define AMP_CLARK 1 // 等幅值克拉克变换

/**
 * @brief 克拉克变换
 * @param alpha 输出的alpha轴分量
 * @param beta 输出的beta轴分量
 * @param Ia 输入的a相电流
 * @param Ib 输入的b相电流
 * @param Ic 输入的c相电流
 */
void FOC_Clark(float *alpha, float *beta,
               float Ia, float Ib, float Ic)
{
#if AMP_CLARK
    *alpha = Ia;
    *beta = (Ib - Ic) / sqrtf(3.0f);
#else
    *alpha = (3.0f / 2.0f) * Ia;
    *beta = (3.0f / 2.0f) * ((Ib - Ic) / sqrt(3.0f));
#endif
}

/**
 * @brief 帕克变换
 * @param d 输出的d轴分量
 * @param q 输出的q轴分量
 * @param alpha 输入的alpha轴分量
 * @param beta 输入的beta轴分量
 * @param theta 输入角度
 */
void FOC_Park(float *d, float *q,
              float alpha, float beta,
              float theta)
{
    *d = alpha * cosf(theta) + beta * sinf(theta);
    *q = -alpha * sinf(theta) + beta * cosf(theta);
}
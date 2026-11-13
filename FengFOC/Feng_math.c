#include "Feng_math.h"
#include <math.h>

void FengFOC_Clark(float u_a, float u_b, float u_c, float *alpha, float *beta)
{
#if 1 // 等幅值克拉克变换
    *alpha = u_a;
    *beta = (u_b - u_c) / FengFOC_SQRT3;
#else
    *alpha = 1.5f * u_a;
    *beta = 1.5f * ((u_b - u_c) / FengFOC_SQRT3);
#endif
}

void FengFOC_InverseClark(float alpha, float beta, float *u_a, float *u_b, float *u_c)
{
    *u_a = alpha;
    *u_b = -0.5f * alpha + (FengFOC_SQRT3 / 2.0f) * beta;
    *u_c = -0.5f * alpha - (FengFOC_SQRT3 / 2.0f) * beta;
}

void FengFOC_Park(float u_alpha, float u_beta, float sine, float cosine, float *u_d, float *u_q)
{
    *u_d = u_alpha * cosine + u_beta * sine;
    *u_q = -u_alpha * sine + u_beta * cosine;
}

void FengFOC_InversePark(float u_d, float u_q, float sine, float cosine, float *u_alpha, float *u_beta)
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
void FengFOC_SinCos(float theta, float *sine, float *cosine)
{
    *sine = sinf(theta);
    *cosine = cosf(theta);
}
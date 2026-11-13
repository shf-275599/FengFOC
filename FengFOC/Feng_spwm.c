#include "Feng_spwm.h"

void FengFOC_BipolarSPWM(float u_alpha, float u_beta,
                     float *u_a, float *u_b, float *u_c)
{
    /* 克拉克逆变换，将 alpha-beta 坐标系转换为三相电压坐标系 */
    FengFOC_InverseClark(u_alpha, u_beta, u_a, u_b, u_c);

    /* 中心化：−0.5~+0.5 → 0~1（无量纲） */
    *u_a += 0.5f;
    *u_b += 0.5f;
    *u_c += 0.5f;

    /* 限幅：在归一化域做，边界是常数，上下限都防 */
    if (*u_a < 0.0f)
        *u_a = 0.0f;
    else if (*u_a > 1.0f)
        *u_a = 1.0f;
    if (*u_b < 0.0f)
        *u_b = 0.0f;
    else if (*u_b > 1.0f)
        *u_b = 1.0f;
    if (*u_c < 0.0f)
        *u_c = 0.0f;
    else if (*u_c > 1.0f)
        *u_c = 1.0f;
}
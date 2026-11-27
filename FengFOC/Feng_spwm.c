#include "Feng_SPWM.h"

/**
 * @brief SPWM输出
 * @param u_alpha 输入的 α 轴电压，已除以母线电压的归一化值，线性区 ±0.5
 * @param u_beta 输入的 β 轴电压，归一化值，范围同 u_alpha
 * @param d_a 输出的 A 相占空比，0.0~1.0
 * @param d_b 输出的 B 相占空比，0.0~1.0
 * @param d_c 输出的 C 相占空比，0.0~1.0
 * @note   零序注入方式由函数内 #if 开关编译期选择：外层总开关 + 内层二选一
 */
void FengFOC_SPWM(float u_alpha, float u_beta,
                  float *d_a, float *d_b, float *d_c)
{
    /* 克拉克逆变换，将 alpha-beta 坐标系转换为三相电压坐标系 */
    InverseClark(u_alpha, u_beta, d_a, d_b, d_c);

#if CONFIG_SPWM_INJECT_MODE == SPWM_NO_INJECT // 零序注入总开关：1=开启注入，0=关闭（纯 SPWM）

#elif CONFIG_SPWM_INJECT_MODE == SPWM_ZERO_INJECT            // 注入方式：1=min-max 注入（等效 SVPWM），0=三次谐波注入
    float vmax, vmin, vz;
    /* min-max 注入（等效 SVPWM）：零序分量把三相包络中点拉回 0 */
    vmax = (*d_a > *d_b) ? ((*d_a > *d_c) ? *d_a : *d_c)
                         : ((*d_b > *d_c) ? *d_b : *d_c);
    vmin = (*d_a < *d_b) ? ((*d_a < *d_c) ? *d_a : *d_c)
                         : ((*d_b < *d_c) ? *d_b : *d_c);
    vz = -0.5f * (vmax + vmin);

    /* 零序注入：三相同时叠加 vz，线电压中相互抵消 */
    *d_a += vz;
    *d_b += vz;
    *d_c += vz;
#elif CONFIG_SPWM_INJECT_MODE == SPWM_TRIPLE_HARMONIC_INJECT // 三次谐波零序注入
    float mag2, uz;
    /* 三次谐波零序，多项式展开免 atan2/cosf：uz = -α(α²-3β²)/(6(α²+β²)) */
    mag2 = u_alpha * u_alpha + u_beta * u_beta;
    if (mag2 > 1.0e-9f)
    {
        uz = -u_alpha * (u_alpha * u_alpha - 3.0f * u_beta * u_beta) / (6.0f * mag2);
    }
    else
    {
        uz = 0.0f; /* 电压矢量为 0 时不注入，防除零 */
    }

    /* 零序同时叠加到三相：线电压中抵消，不进入电机 */
    *d_a += uz;
    *d_b += uz;
    *d_c += uz;
#endif

    /* 中心化（占空比没有负数）：−0.5~+0.5 → 0~1（无量纲） */
    *d_a += 0.5f;
    *d_b += 0.5f;
    *d_c += 0.5f;
}

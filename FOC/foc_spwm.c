#include "foc_spwm.h"
#include "foc_math.h"
#include <math.h>
#include <stdio.h>

/**
 * @brief 双极性SPWM输出
 * @param d 输入的 d 轴电压命令，单位 V，范围 -6.0~+6.0（SPWM_POWER/2，超过会被限幅削顶）
 * @param q 输入的 q 轴电压命令，单位 V，范围同d
 * @param theta 输入的电角度，单位 rad，一个电周期 2π
 */
void FOC_BipolarSPWM(float d, float q, float theta)
{
    float sine, cosine;
    float alpha, beta;
    float Ua, Ub, Uc;
    float half_power = SPWM_POWER / 2.0f; // 电压中心化

    /* 计算正弦和余弦值（只需要计算一次），用于 Park 变换 */
    FOC_SinCos(theta, &sine, &cosine);
    /* 帕克逆变换，将 d-q 坐标系转换为 alpha-beta 坐标系 */
    FOC_InversePark(&alpha, &beta, d, q, sine, cosine);
    /* 克拉克逆变换，将 alpha-beta 坐标系转换为三相电压坐标系 */
    FOC_InverseClark(&Ua, &Ub, &Uc, alpha, beta);

    /* 电压中心化，将三相电压转换为 0-12V 范围，而不是 -12V-12V 范围 */
    Ua += half_power;
    Ub += half_power;
    Uc += half_power;

    // ========== 核心换算：电压 → CCR 计数值 ==========
    // CCR = (U / Ubus) * SPWM_ARR，其中 Ubus 是电池电压，SPWM_ARR 是 PWM 周期
    uint32_t ccr_a = (uint32_t)(Ua / SPWM_POWER * SPWM_ARR);
    uint32_t ccr_b = (uint32_t)(Ub / SPWM_POWER * SPWM_ARR);
    uint32_t ccr_c = (uint32_t)(Uc / SPWM_POWER * SPWM_ARR);

    // 限幅！防止超范围导致PWM异常，非常重要
    if (ccr_a > SPWM_ARR)
        ccr_a = SPWM_ARR;
    if (ccr_b > SPWM_ARR)
        ccr_b = SPWM_ARR;
    if (ccr_c > SPWM_ARR)
        ccr_c = SPWM_ARR;

    A_H_SET_PWM(ccr_a);
    B_H_SET_PWM(ccr_b);
    C_H_SET_PWM(ccr_c);

    // printf("%f, %ld, %ld, %ld, %f, %f, %f, %f, %f\r\n", theta + 10.0f, ccr_a, ccr_b, ccr_c, alpha, beta, Ua, Ub, Uc);
}
#include "Feng_svpwm.h"

#define SECTOR_1 1
#define SECTOR_2 2
#define SECTOR_3 3
#define SECTOR_4 4
#define SECTOR_5 5
#define SECTOR_6 6
#define SECTOR_NULL 0

/**
 * @brief 七段式 SVPWM 空间矢量合成（XYZ 查表法）
 * @param u_alpha 输入的 α 轴电压，已除以母线电压的归一化值，线性区幅值 ≤ 1/√3 ≈ 0.577
 * @param u_beta 输入的 β 轴电压，归一化值，范围同 u_alpha
 * @param d_u 输出的 U 相占空比，0.0~1.0
 * @param d_v 输出的 V 相占空比，0.0~1.0
 * @param d_w 输出的 W 相占空比，0.0~1.0
 * @note   内部 Ts、Vdc 均归一化为 1：输入为归一化电压时，中间量 T1/T2 自动
 *         成为“占空比意义上的时间”，输出直接是 0~1 占空比。步骤：
 *         1. 计算 X、Y、Z（系数 K = √3·Ts/Vdc，归一化后即 √3）
 *         2. 用 X、Y、Z 的正负号编码判断物理扇区 I~VI
 *         3. 查表得到两个相邻非零矢量的作用时间 T1、T2
 *         4. 过调制时等比压缩，保证 T1 + T2 ≤ Ts
 *         5. 计算七段式三相时间 Ta、Tb、Tc，并按扇区分配给 U/V/W
 *         6. 除以 Ts 输出 0~1 占空比
 */
void FengFOC_SVPWM(float u_alpha, float u_beta,
                   float *d_u, float *d_v, float *d_w)
{
    float Ts = 1.0f; // PWM 周期归一化，后续计算只有比值运算，量纲链闭合

    /* ========== 步骤一：计算 X、Y、Z ========== */
    float K = FengFOC_SQRT3 * Ts; /* 单位 s/V */
    float temp = 0.5f * u_beta;
    float X = K * u_beta;
    float Y = K * (FengFOC_SQRT3_2 * u_alpha + temp);
    float Z = K * (-FengFOC_SQRT3_2 * u_alpha + temp);

    /* ========== 步骤二：符号编码判扇区 ==========
     * 物理扇区 I~VI 对应 (X,Y,Z) 符号：
     *   I:(+,+,-)  II:(+,+,+)  III:(+,-,+)
     *   IV:(-,-,+) V:(-,-,-)   VI:(-,+,-)
     */
    uint8_t code = (uint8_t)((X > 0.0f) +
                             2 * (Y > 0.0f) +
                             4 * (Z > 0.0f));

    uint8_t sector;
    switch (code)
    {
    case 3:
        sector = SECTOR_1; // (+,+,-)
        break;
    case 7:
        sector = SECTOR_2; // (+,+,+)
        break;
    case 5:
        sector = SECTOR_3; // (+,-,+)
        break;
    case 4:
        sector = SECTOR_4; // (-,-,+)
        break;
    case 0:
        sector = SECTOR_5; // (-,-,-)
        break;
    case 2:
        sector = SECTOR_6; //  (-,+,-)
        break;
    default:
        sector = SECTOR_NULL;
        break;
    }

    if (sector == SECTOR_NULL)
    {
        *d_u = 0.5f;
        *d_v = 0.5f;
        *d_w = 0.5f;
        return;
    }

    /* ========== 步骤三：查表得到 T1、T2 ==========
     * 作用时间\扇区   I     II     III    IV    V     VI
     * T1             -Z     Z      X     -X    -Y     Y
     * T2              X     Y     -Y      Z    -Z    -X
     */
    float T1, T2;
    switch (sector)
    {
    case SECTOR_1:
        T1 = -Z;
        T2 = X;
        break;
    case SECTOR_2:
        T1 = Z;
        T2 = Y;
        break;
    case SECTOR_3:
        T1 = X;
        T2 = -Y;
        break;
    case SECTOR_4:
        T1 = -X;
        T2 = Z;
        break;
    case SECTOR_5:
        T1 = -Y;
        T2 = -Z;
        break;
    case SECTOR_6:
        T1 = Y;
        T2 = -X;
        break;
    default:
        *d_u = 0.5f;
        *d_v = 0.5f;
        *d_w = 0.5f;
        return;
    }
    if (T1 < 0.0f)
        T1 = 0.0f;
    if (T2 < 0.0f)
        T2 = 0.0f;

    /* ========== 步骤四：过调制等比压缩 ========== */
    if ((T1 + T2) > Ts)
    {
        float sum = T1 + T2;
        float scale = Ts / sum;
        T1 *= scale;
        T2 *= scale;
    }

    /* ========== 步骤五：七段式状态切换的时间 ==========
     * Tcm1 = (Ts - T1 - T2) / 4
     * Tcm2 = Tcm1 + T2 / 2
     * Tcm3 = Tcm2 + T1 / 2
     */
    float Tcm1 = (Ts - T1 - T2) * 0.25f;
    float Tcm2 = Tcm1 + T1 * 0.5f;
    float Tcm3 = Tcm2 + T2 * 0.5f;

    /* 高电平时间 */
    float Ton1 = Ts - Tcm1 * 2.0f; // 高电平时间
    float Ton2 = Ts - Tcm2 * 2.0f; // 高电平时间
    float Ton3 = Ts - Tcm3 * 2.0f; // 高电平时间

    /* ========== 步骤六：按扇区分配三相 ==========
     * 扇区     I     II     III    IV      V     VI
     * Tcm1    Ta     Tb     Tb     Tc     Tc    Ta
     * Tcm2    Tb     Ta     Tc     Tb     Ta    Tc
     * Tcm3    Tc     Tc     Ta     Ta     Tb    Tb
     * 或
     * Ta     Tcm1   Tcm2   Tcm3   Tcm3   Tcm2   Tcm1
     * Tb     Tcm2   Tcm1   Tcm1   Tcm2   Tcm3   Tcm3
     * Tc     Tcm3   Tcm3   Tcm2   Tcm1   Tcm1   Tcm2
     */
    float duty_A, duty_B, duty_C;
    switch (sector)
    {
    case SECTOR_1:
        duty_A = Ton1;
        duty_B = Ton2;
        duty_C = Ton3;
        break;
    case SECTOR_2:
        duty_A = Ton2;
        duty_B = Ton1;
        duty_C = Ton3;
        break;
    case SECTOR_3:
        duty_A = Ton3;
        duty_B = Ton1;
        duty_C = Ton2;
        break;
    case SECTOR_4:
        duty_A = Ton3;
        duty_B = Ton2;
        duty_C = Ton1;
        break;
    case SECTOR_5:
        duty_A = Ton2;
        duty_B = Ton3;
        duty_C = Ton1;
        break;
    case SECTOR_6:
        duty_A = Ton1;
        duty_B = Ton3;
        duty_C = Ton2;
        break;
    default:
        duty_A = 0.1f * Ts;
        duty_B = 0.1f * Ts;
        duty_C = 0.1f * Ts;
        break;
    }

    /* ========== 步骤七：输出 0~1 占空比 ========== */
    *d_u = duty_A / Ts;
    *d_v = duty_B / Ts;
    *d_w = duty_C / Ts;
}
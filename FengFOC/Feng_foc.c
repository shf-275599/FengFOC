#include "Feng_foc.h"

#include "UserData_Config.h"
#include "UserData_Function.h"

FengFOC_SYSTEM_Typedef_t Feng;
volatile uint8_t theta_get_flag;
float theta;

static void FOC_PWM_MOTOR(FengFOC_SYSTEM_Typedef_t *foc, float u_alpha, float u_beta)
{
    uint32_t duty_a, duty_b, duty_c;

    FOC_BipolarSPWM(u_alpha, u_beta,
                    &foc->foc.Du, &foc->foc.Dv, &foc->foc.Dw);

    /* 反归一化：占空比 → CCR 计数值（量纲：计数） */
    duty_a = (uint32_t)(foc->foc.Du * foc->motor.PWM_ARR);
    duty_b = (uint32_t)(foc->foc.Dv * foc->motor.PWM_ARR);
    duty_c = (uint32_t)(foc->foc.Dw * foc->motor.PWM_ARR);

    User_PwmDuty_Set(duty_a, duty_b, duty_c);
}

static void FOC_Calculate_HighPriority_Loop(void)
{
    float sine, cosine;
    /* 计算正弦和余弦值（只需要计算一次），用于 Park（逆）变换 */
    FOC_SinCos(theta, &sine, &cosine);
    /* 帕克逆变换，将 d-q 坐标系转换为 alpha-beta 坐标系 */
    FOC_InversePark(Feng.foc.Ud, Feng.foc.Uq, sine, cosine,
                    &Feng.foc.Ualpha, &Feng.foc.Ubeta);

    /* 通过 PWM 占空比驱动电机，并将 αβ 坐标系的电压转换为占空比后进行归一化：电压 → 占空比（量纲：无量纲 0~1） */
    FOC_PWM_MOTOR(&Feng, Feng.foc.Ualpha / Feng.motor.VBUS, Feng.foc.Ubeta / Feng.motor.VBUS);
}

static void FOC_Calculate_LowPriority_Loop(void)
{
}

void FOC_HighPriority_Loop(void)
{
    FOC_Calculate_HighPriority_Loop();
}

void FOC_LowPriority_Loop(void)
{
    FOC_Calculate_LowPriority_Loop();
}

void FOC_Main_Loop(void)
{
    /* 上电初始化的参数 */
    static uint8_t count = 0;
    if (count == 0)
    {
        FOC_Print_Init(&Feng.print);
        User_Motor_Init(&Feng);
        Feng.foc.Uq = 3.0f; // 测试
        count ^= 1;
    }

    if (theta_get_flag)
    {
        theta_get_flag = 0;
        FOC_Print_Loop(&Feng.print);
    }
}
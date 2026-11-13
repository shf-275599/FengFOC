#include "Feng_foc.h"

#include "UserData_Config.h"
#include "UserData_Function.h"

FOC_SYSTEM_Typedef_t foc_sys;
volatile uint8_t theta_get_flag;
float theta;

static void FOC_PWM_MOTOR(FOC_SYSTEM_Typedef_t *foc, float u_alpha, float u_beta)
{
    FOC_BipolarSPWM(u_alpha, u_beta,
                    &foc->foc.Du, &foc->foc.Dv, &foc->foc.Dw);

    /* 反归一化：占空比 → CCR 计数值（量纲：计数） */
    foc->foc.Du = (uint32_t)(foc->foc.Du * foc->motor.Duty);
    foc->foc.Dv = (uint32_t)(foc->foc.Dv * foc->motor.Duty);
    foc->foc.Dw = (uint32_t)(foc->foc.Dw * foc->motor.Duty);

    User_PwmDuty_Set(foc->foc.Du, foc->foc.Dv, foc->foc.Dw);
}

static void FOC_Calculate_HighPriority_Loop(void)
{
    float sine, cosine;
    /* 计算正弦和余弦值（只需要计算一次），用于 Park（逆）变换 */
    FOC_SinCos(theta, &sine, &cosine);
    /* 帕克逆变换，将 d-q 坐标系转换为 alpha-beta 坐标系 */
    FOC_InversePark(foc_sys.foc.Ud, foc_sys.foc.Uq, sine, cosine,
                    &foc_sys.foc.Ualpha, &foc_sys.foc.Ubeta);

    /* 通过 PWM 占空比驱动电机，并将 αβ 坐标系的电压转换为占空比后进行归一化：电压 → 占空比（量纲：无量纲 0~1） */
    FOC_PWM_MOTOR(&foc_sys, foc_sys.foc.Ualpha / MOTOR_POWER, foc_sys.foc.Ubeta / MOTOR_POWER);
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
        FOC_Print_Init(&foc_sys.print);
        User_Motor_Init(&foc_sys);
        foc_sys.foc.Uq = 3.0f; // 测试
        count ^= 1;
    }

    if (theta_get_flag)
    {
        theta_get_flag = 0;
        FOC_Print_Loop(&foc_sys.print);
    }
}
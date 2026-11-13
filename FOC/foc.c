#include "foc.h"

#include "UserData_Config.h"
#include "UserData_Function.h"

FOC_SYSTEM_Typedef_t foc;
uint8_t theta_get_flag;

static void FOC_PWM_MOTOR(FOC_SYSTEM_Typedef_t *foc, float u_alpha, float u_beta)
{
    FOC_BipolarSPWM(u_alpha, u_beta,
                    &foc->spwm.u_a, &foc->spwm.u_b, &foc->spwm.u_c);

    /* 反归一化：占空比 → CCR 计数值（量纲：计数） */
    foc->spwm.duty_a = (uint32_t)(foc->spwm.u_a * foc->spwm.pwm_arr);
    foc->spwm.duty_b = (uint32_t)(foc->spwm.u_b * foc->spwm.pwm_arr);
    foc->spwm.duty_c = (uint32_t)(foc->spwm.u_c * foc->spwm.pwm_arr);

    User_PwmDuty_Set(foc->spwm.duty_a, foc->spwm.duty_b, foc->spwm.duty_c);
}

static void FOC_Calculate_HighPriority_Loop(void)
{
    float sine, cosine;
    /* 计算正弦和余弦值（只需要计算一次），用于 Park（逆）变换 */
    FOC_SinCos(foc.spwm.theta, &sine, &cosine);
    /* 帕克逆变换，将 d-q 坐标系转换为 alpha-beta 坐标系 */
    FOC_InversePark(foc.spwm.u_d, foc.spwm.u_q, sine, cosine,
                    &foc.spwm.u_alpha, &foc.spwm.u_beta);

    /* 通过 PWM 占空比驱动电机，并将 αβ 坐标系的电压转换为占空比后进行归一化：电压 → 占空比（量纲：无量纲 0~1） */
    FOC_PWM_MOTOR(&foc, foc.spwm.u_alpha / MOTOR_POWER, foc.spwm.u_beta / MOTOR_POWER);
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
        FOC_Print_Init(&foc.print);
        User_Motor_Init(&foc);
        foc.spwm.u_q = 3.0f; // 测试
        count ^= 1;
    }

    if (theta_get_flag)
    {
        theta_get_flag = 0;
        FOC_Print_Loop(&foc.print);
    }
}
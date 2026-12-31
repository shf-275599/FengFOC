#include "Feng_Identify.h"
#include "UserData_Function.h"

/**
 * @brief 离线读取电机相电阻 Rs = ΔU / ΔI，两点法，放到初始化中运行
 * @note 需要 SPWM/SVPWM、电流计算、编码器使能
 * @note 需提前定位好电机角度到零位，建议在 VF 模式或电流单闭环模式下进行测量
 */
void Identify_Rs_Offline(IDENTIFY_Typedef_t *identify)
{
    if ((CONFIG_IDENTIFY_MODE == 1) || (CONFIG_IDENTIFY_MODE == 2))
    {
        /* D 轴注入一半 Uh 并等待电机稳定 */
        identify->run.Step = 1;
        identify->run.Output_Ud = identify->run.Set_Uh / 2.0f;
        User_Delay((uint32_t)identify->run.Set_Delay);

        /* 采集此时的 D 轴电流 */
        float Current = identify->run.Input_Id;

        /* D 轴注入全部 Uh 并等待电机稳定 */
        identify->run.Output_Ud = identify->run.Set_Uh;
        User_Delay((uint32_t)identify->run.Set_Delay);

        /* 采集此时的 D 轴电流 */
        identify->run.Current_h = identify->run.Input_Id;

        /* 计算电机相电阻 = (Uh - (Uh / 2)) / ΔI = Uh / (2 * ΔI) */
        identify->Rs = identify->run.Set_Uh / (2.0f * (identify->run.Current_h - Current));
        identify->run.Output_Ud = 0.0f;
        identify->run.Step = 2;

        /* 延时为电感参数辨识提高时间 */
        User_Delay((uint32_t)(identify->run.Set_Delay * 10.0f));
    }
}

/**
 * @brief 离线读取电机磁链，空载测 E0 / We，E0 = Uq - Iq * Rs，放到初始化中运行
 * @note 需要 SPWM/SVPWM、电流计算、编码器使能，建议在电流单闭环模式下进行测量
 */
void Identify_Flux_Offline(IDENTIFY_Typedef_t *identify)
{
    if (CONFIG_IDENTIFY_MODE == 3)
    {
        identify->run.Step = 1;
        /* Q 轴注入全部 Us 并等待电机稳定 */
        identify->run.Output_Uq = identify->run.Set_Us;

        /* 延时 10 倍的 Set_Delay 的时间 */
        User_Delay((uint32_t)(identify->run.Set_Delay * 10.0f));

        /* 此时计算磁链大小 */
        /* 此时电机稳定 */
        /* 辨识途中需要保持 PWM 计算使能，控制器失能 */
        identify->Flux = (identify->run.Output_Uq -
                          identify->run.Input_Iq * identify->Rs) /
                         identify->run.Input_We;
        identify->run.Step = 3;
    }
}

/**
 * @brief 离线读取电机相电感 L = R * t / ln(20)，阶跃响应法，放到离散周期中运行
 * @note 需要 SVPWM/SPWM、电流计算、编码器使能
 */
void Identify_Ls_Offline(IDENTIFY_Typedef_t *identify)
{
    /* 如果无电机极性辨识进程则直接不参与下面计算 */
    if ((identify->run.Step >= 3) || (!CONFIG_IDENTIFY_MODE))
    {
        return;
    }

    if (identify->run.Step == 2)
    {
        if (CONFIG_IDENTIFY_MODE == 1)
        {
            /* D 轴注入全部 Uh 并记录电流达到时间 */
            identify->run.Output_Ud = identify->run.Set_Uh;
            identify->run.Time++;

            /* 若达 95% 预定电流则计算 Ls */
            if (identify->run.Input_Id >= identify->run.Current_h * 0.95f)
            {
                identify->Ld = identify->Rs *
                               identify->run.Time *
                               (float)PMSM_RUN_T *
                               (float)Value_INV_ln20;
                identify->Lq = identify->Ld;
                identify->run.Output_Ud = 0.0f;
                identify->run.Time = 0;
                identify->run.Step = 3;
            }
        }
        else
        {
            static uint8_t Ls_Flag = 0;
            if (Ls_Flag == 0)
            {
                /* D 轴注入全部 Uh 并记录电流达到时间 */
                identify->run.Output_Ud = identify->run.Set_Uh;
                identify->run.Time++;

                /* 若达95%预定电流则计算 Ld */
                if (identify->run.Input_Id >= identify->run.Current_h * 0.95f)
                {
                    identify->Ld = identify->Rs *
                                   identify->run.Time *
                                   (float)PMSM_RUN_T *
                                   (float)Value_INV_ln20;
                    identify->run.Output_Ud = 0.0f;
                    identify->run.Time = 0;
                    Ls_Flag = !Ls_Flag;
                }
            }
            else
            {
                /* Q 轴注入全部 Uh 并记录电流达到时间 */
                /* 使用当前锁定的位置记录电流 */
                identify->run.Output_Uq = identify->run.Set_Uh;
                identify->run.Time++;

                /* 若达 95% 预定电流则计算 Lq */
                if (identify->run.Input_Iq >= identify->run.Current_h * 0.95f)
                {
                    identify->Lq = identify->Rs *
                                   identify->run.Time *
                                   (float)PMSM_RUN_T *
                                   (float)Value_INV_ln20;
                    identify->run.Output_Uq = 0.0f;
                    identify->run.Time = 0;
                    identify->run.Step = 3;
                }
            }
        }
    }
}
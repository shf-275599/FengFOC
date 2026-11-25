#ifndef __USERDATA_TRANSFERPARAMETER_H__
#define __USERDATA_TRANSFERPARAMETER_H__

#include "FengFOC.h"

static inline void User_Transfer_Parameter_Init(FengFOC_SYSTEM_Typedef_t *user)
{
    /* 电流环参数 */
    user->transfer.Current_D.Kp = 2.0f;
    user->transfer.Current_D.Ki = 18800.0f;
    user->transfer.Current_D.Kd = 0.0f;
    user->transfer.Current_D.Wc = 100.0f;
    user->transfer.Current_D.OutMax = 6.0f; // 12V 母线 SVPWM 线性区 ≈ 6.9V，取 ±6V
    user->transfer.Current_D.OutMin = -6.0f;
    user->transfer.Current_D.IntMax = 8.0f; // 积分限幅略宽于输出限幅
    user->transfer.Current_D.IntMin = -8.0f;

    user->transfer.Current_Q.Kp = 2.0f;
    user->transfer.Current_Q.Ki = 18800.0f;
    user->transfer.Current_Q.Kd = 0.0f;
    user->transfer.Current_Q.Wc = 100.0f;
    user->transfer.Current_Q.OutMax = 6.0f;
    user->transfer.Current_Q.OutMin = -6.0f;
    user->transfer.Current_Q.IntMax = 10.0f; // Q 轴积分更宽：要扛负载和反电动势残余
    user->transfer.Current_Q.IntMin = -10.0f;

    /* 转速环参数 */
    user->transfer.Velocity.Kp = 0.01f;
    user->transfer.Velocity.Ki = 0.5f;
    user->transfer.Velocity.Kd = 0.0f;
    user->transfer.Velocity.Wc = 100.0f;
    user->transfer.Velocity.OutMax = 1.6f;
    user->transfer.Velocity.OutMin = -1.6f;
    user->transfer.Velocity.IntMax = 2.0f;
    user->transfer.Velocity.IntMin = -2.0f;

    /* 位置环参数 */
    user->transfer.Position.Kp = 80.0f;
    user->transfer.Position.Ki = 0.0f;
    user->transfer.Position.Kd = 0.0f;
    user->transfer.Position.Wc = 100.0f;
    user->transfer.Position.OutMax = 10.0f;
    user->transfer.Position.OutMin = -10.0f;
    user->transfer.Position.IntMax = 10.0f;
    user->transfer.Position.IntMin = -10.0f;

    /* 响应倍数参数 */
    user->value.Response = 5; // 响应带宽倍数(核心参数)

    /* 滤波器参数 */
    user->transfer.LPF_D.Wc = 31415.96f;     // 电机D轴电流滤波->截止频率
    user->transfer.LPF_Q.Wc = 31415.96f;     // 电机Q轴电流滤波->截止频率
    user->transfer.LPF_encoder.Wc = 2000.0f; // 速度信号滤波->截止频率

    /* 锁相环参数 */
    user->transfer.PLL_encoder.Kp = 848.528f;  // 锁相环->比例项增益
    user->transfer.PLL_encoder.Ki = 360000.0f; // 锁相环->积分项增益

    /* 最速控制参数 */
#if IS_LTD_MODE
    user->transfer.LTD.r = 0.3f; // LTD最速控制->跟踪因子2rad/s合适
#endif

#if CONFIG_VELOCITY_FF
    user->value.VelFF_Beta = 62.8f; // (float)转速环角频率(前馈补偿参数)
#endif

    /* 电机本体参数 */
    user->motor.identify.Rs = 5.9842254066f;   // 相线电阻，Ω
    user->motor.identify.Ld = 0.00075569f;     // D 轴电感，H
    user->motor.identify.Lq = 0.00088331f;     // Q 轴电感，H
    user->motor.identify.Flux = 0.0080110757f; // 磁链，Wb
}

#endif

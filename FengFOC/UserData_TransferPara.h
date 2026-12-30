#ifndef __USERDATA_TRANSFERPARA_H__
#define __USERDATA_TRANSFERPARA_H__

#include "FengFOC.h"

static inline void User_Transfer_Parameter_Init(FengFOC_SYSTEM_Typedef_t *user)
{
#if CONFIG_MOTOR == 0x00 // 2208 电机
    /* 电流环参数 */
    float Bandwidth = Value_2PI / PMSM_RUN_T / 20; // 电流环带宽 ωc = 2π · fs / N（rad/s），下游 Kp = L · ωc、Ki = R · ωc 零极点对消
    user->transfer.Current_D.Kp = user->motor.identify.Ld * Bandwidth;
    user->transfer.Current_D.Ki = user->motor.identify.Rs * Bandwidth;
    user->transfer.Current_D.Kd = 0.0f;
    user->transfer.Current_D.Wc = 100.0f;
    user->transfer.Current_D.OutMax = 6.9f; // 影响电机电压 -> 转矩
    user->transfer.Current_D.OutMin = -6.9f;
    user->transfer.Current_D.IntMax = 6.9f; // 影响稳态电压 -> 稳态电流维持能力
    user->transfer.Current_D.IntMin = -6.9f;

    user->transfer.Current_Q.Kp = user->motor.identify.Lq * Bandwidth;
    user->transfer.Current_Q.Ki = user->motor.identify.Rs * Bandwidth;
    user->transfer.Current_Q.Kd = 0.0f;
    user->transfer.Current_Q.Wc = 100.0f;
    user->transfer.Current_Q.OutMax = 6.9f;
    user->transfer.Current_Q.OutMin = -6.9f;
    user->transfer.Current_Q.IntMax = 6.9f;
    user->transfer.Current_Q.IntMin = -6.9f;

    /* 转速环参数 */
    user->transfer.Velocity.Kp = 0.01f;
    user->transfer.Velocity.Ki = 0.95f;
    user->transfer.Velocity.Kd = 0.0f;
    user->transfer.Velocity.Wc = 100.0f;
    user->transfer.Velocity.OutMax = 1.5f; // 转矩命令 → 加速度、带载能力
    user->transfer.Velocity.OutMin = -1.5f;
    user->transfer.Velocity.IntMax = 1.5f; // 稳态负载电流 → 恒速精度
    user->transfer.Velocity.IntMin = -1.5f;

    /* 位置环参数 */
    user->transfer.Position.Kp = 40.0f;
    user->transfer.Position.Ki = 0.0f;
    user->transfer.Position.Kd = 0.1f;
    user->transfer.Position.Wc = 100.0f;
    user->transfer.Position.OutMax = 150; // 巡航速度 → 到位时间，基速：12/√3/(P*ψ)≈188rad/s
    user->transfer.Position.OutMin = -150;
    user->transfer.Position.IntMax = 50; // 稳态速度偏置 → 定位残差
    user->transfer.Position.IntMin = -50;

#elif CONFIG_MOTOR == 0x01 // 4006 电机
    /* 电流环参数 */
    float Bandwidth = Value_2PI / PMSM_RUN_T / 20; // 电流环带宽 ωc = 2π · fs / N（rad/s），下游 Kp = L · ωc、Ki = R · ωc 零极点对消
    user->transfer.Current_D.Kp = user->motor.identify.Ld * Bandwidth;
    user->transfer.Current_D.Ki = user->motor.identify.Rs * Bandwidth;
    user->transfer.Current_D.Kd = 0.0f;
    user->transfer.Current_D.Wc = 100.0f;
    user->transfer.Current_D.OutMax = 6.9f; // 影响电机电压 -> 转矩
    user->transfer.Current_D.OutMin = -6.9f;
    user->transfer.Current_D.IntMax = 6.9f; // 影响稳态电压 -> 稳态电流维持能力
    user->transfer.Current_D.IntMin = -6.9f;

    user->transfer.Current_Q.Kp = user->motor.identify.Lq * Bandwidth;
    user->transfer.Current_Q.Ki = user->motor.identify.Rs * Bandwidth;
    user->transfer.Current_Q.Kd = 0.0f;
    user->transfer.Current_Q.Wc = 100.0f;
    user->transfer.Current_Q.OutMax = 6.9f;
    user->transfer.Current_Q.OutMin = -6.9f;
    user->transfer.Current_Q.IntMax = 6.9f;
    user->transfer.Current_Q.IntMin = -6.9f;

    /* 转速环参数 */
    user->transfer.Velocity.Kp = 0.01f;
    user->transfer.Velocity.Ki = 0.95f;
    user->transfer.Velocity.Kd = 0.0f;
    user->transfer.Velocity.Wc = 100.0f;
    user->transfer.Velocity.OutMax = 1.5f; // 转矩命令 → 加速度、带载能力
    user->transfer.Velocity.OutMin = -1.5f;
    user->transfer.Velocity.IntMax = 1.5f; // 稳态负载电流 → 恒速精度
    user->transfer.Velocity.IntMin = -1.5f;

    /* 位置环参数 */
    user->transfer.Position.Kp = 40.0f;
    user->transfer.Position.Ki = 0.0f;
    user->transfer.Position.Kd = 0.1f;
    user->transfer.Position.Wc = 100.0f;
    user->transfer.Position.OutMax = 150; // 巡航速度 → 到位时间，基速：12/√3/(P*ψ)≈188rad/s
    user->transfer.Position.OutMin = -150;
    user->transfer.Position.IntMax = 50; // 稳态速度偏置 → 定位残差
    user->transfer.Position.IntMin = -50;
#endif

    /* 响应倍数参数 */
    user->value.Response = 5; // 响应带宽倍数(核心参数)

    /* 滤波器参数 */
    user->transfer.LPF_D.Wc = 31415.96f;     // 电机D轴电流滤波->截止频率
    user->transfer.LPF_Q.Wc = 31415.96f;     // 电机Q轴电流滤波->截止频率
#if CONFIG_MOTOR == 0x00                     // 2208 电机
    user->transfer.LPF_encoder.Wc = 2000.0f; // 速度信号滤波->截止频率
#elif CONFIG_MOTOR == 0x01                   // 4006 电机
    user->transfer.LPF_encoder.Wc = 500.0f; // 速度信号滤波->截止频率
#endif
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

// +---------------------------------------------------------+
// |                电机参数辨识Parameter设计                   |
// +---------------------------------------------------------+
/* 电机参数辨识设计的参数变量 */
#if CONFIG_MOTOR == 0x00
    user->motor.identify.run.Set_Uh = 2.0f;     // 电阻电感辨识注入电压幅值
    user->motor.identify.run.Set_Us = 3.8f;     // 磁链辨识注入电压幅值
    user->motor.identify.run.Set_Delay = 25.0f; // 辨识中途延时的单位时间
#elif CONFIG_MOTOR == 0x01
    user->motor.identify.run.Set_Uh = 1.0f;     // 电阻电感辨识注入电压幅值
    user->motor.identify.run.Set_Us = 2.0f;     // 磁链辨识注入电压幅值
    user->motor.identify.run.Set_Delay = 25.0f; // 辨识中途延时的单位时间，必须切电流闭环模式测量
#endif
}

#endif

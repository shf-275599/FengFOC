#ifndef __FENGFOC_H__
#define __FENGFOC_H__

#include "main.h"

#include "Feng_spwm.h"
#include "Feng_print.h"

typedef struct
{
    float Real_Speed; // 实际机械角速度，单位 rad/s
    float Real_Pos;   // 实际机械角度，单位 rad
    float Real_We;    // 实际电角速度，单位 rad/s，= Real_Speed × Poles
    float Real_Re;    // 实际电角度，单位 rad

    float Real_offset; // 编码器零点偏置角，单位 rad，标定电角度零位用
} MOTOR_ENCODER_Typedef_t;

typedef struct
{
    float Target_Speed; // 期望的机械角速度
    float Target_Pos;   // 期望的机械角度
    float Target_Id;    // 期望的 D 轴电流，单位 A
    float Target_Iq;    // 期望的 Q 轴电流，单位 A

    float Target_Vf_Uq; // V/F 开环设置的 Uq 电压，单位 V
    float Target_IF_Iq; // V/F 开环设置的 Iq 电流，单位 A

    float Speed_in; // 输入机械角速度，开环时为虚拟给定值
    float Ud_in;    // 输入 D 轴电压（送入逆 Park 的指令），单位 V
    float Uq_in;    // 输入 Q 轴电压（送入逆 Park 的指令），单位 V

    // ================= 修改线(上面可修改，下面为自动计算量) =================
    float Ualpha; // α 轴电压，单位 V，反 Park 输出
    float Ubeta;  // β 轴电压，单位 V

    float Du; // A 相占空比，0.0~1.0
    float Dv; // B 相占空比，0.0~1.0
    float Dw; // C 相占空比，0.0~1.0

    float sine;   // 当前电角度的正弦值
    float cosine; // 当前电角度的余弦值

    float Real_Vbus; // 实时母线电压，单位 V
    float Real_Temp; // 驱动器实时温度，单位 ℃
} MOTOR_FOC_Typedef_t;

typedef struct
{
    uint8_t Poles; // 电机的极对数
    float VBUS;    // 标定的母线电压，单位 V

    int8_t Motor_Dir;   // 电机方向，1 正向 -1 反向
    int8_t Encoder_Dir; // 编码器方向，1 正向 -1 反向
    int8_t PWM_Dir;     // PWM 占空比电平极性，1 正向 -1 反向
    uint32_t PWM_ARR;   // PWM 满占空比计数值，等于定时器 ARR

    int8_t Current_Dir0;    // 相线电流采样方向 0，1 正向 -1 反向
    int8_t Current_Dir1;    // 相线电流采样方向 1，1 正向 -1 反向
    uint8_t Current_Num;    // 电流采样通道，0->AB 相 1->AC 相 2->BC 相
    uint32_t ADC_Precision; // ADC 采样精度（满量程计数值）

    float Amplifier;   // 电流采样运算放大器增益
    float MCU_Voltage; // ADC 电压基准，单位 V
    float Sampling_Rs; // 电流采样电阻阻值，单位 Ω
} MOTOR_QUANTIZE_Typedef_t;

typedef struct
{
    MOTOR_ENCODER_Typedef_t encoder; // 编码器的参数与状态
    MOTOR_FOC_Typedef_t foc;         // FOC 控制的参数与状态
    MOTOR_QUANTIZE_Typedef_t motor;  // 电机与硬件量化参数
    FengFOC_PRINT_Typedef_t print;   // JustFloat 打印帧
} FengFOC_SYSTEM_Typedef_t;

extern FengFOC_SYSTEM_Typedef_t Feng; // 系统全局结构体，对标参考工程的 Sguan

void FengFOC_HighPriority_Loop(void);
void FengFOC_LowPriority_Loop(void);
void FengFOC_Init(void);
void FengFOC_Main_Loop(void);

#endif

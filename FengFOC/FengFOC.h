#ifndef __FENGFOC_H__
#define __FENGFOC_H__

#include "main.h"

#include "Feng_MotorStatus.h"
#include "Feng_SPWM.h"
#include "Feng_SVPWM.h"
#include "Feng_Transceive.h"
#include "Feng_LTD.h"
#include "Feng_PLL.h"
#include "Feng_Filter.h"
#include "Feng_PID.h"
#include "Feng_Feedforward.h"
#include "Feng_Identify.h"
#include "Feng_Optimize.h"

#define PWM_MODE_SPWM 0x00  // SPWM 调制
#define PWM_MODE_SVPWM 0x01 // SVPWM 调制

// ╔═════════════════════════════════════════════════════════╗
// ║                       开环控制模式                       ║
// ╚═════════════════════════════════════════════════════════╝
#define MOTOR_MODE_VF_OPENLOOP 0x00 // VF 压频比开环
#define MOTOR_MODE_IF_OPENLOOP 0x01 // IF流频比开环
// ╔═════════════════════════════════════════════════════════╗
// ║                   闭环控制模式（有传感器）                ║
// ╚═════════════════════════════════════════════════════════╝
#define MOTOR_MODE_Voltag_OPEN 0x02     // 电压开环
#define MOTOR_MODE_Current_SINGLE 0x03  // 电流单闭环
#define MOTOR_MODE_VelCur_DOUBLE 0x04   // 速度-电流串级闭环
#define MOTOR_MODE_PosVelCur_THREE 0x05 // 位置-速度-电流三环

#define CONTROL_PID 0x00   // PID 控制
#define CONTROL_LADRC 0x01 // LADRC 控制
#define CONTROL_SMC 0x02   // SMC 控制
#define CONTROL_STA 0x03   // STA 控制

#define IS_LTD_MODE ((CONFIG_MOTOR_MODE == MOTOR_MODE_VF_OPENLOOP) || \
                     (CONFIG_MOTOR_MODE == MOTOR_MODE_IF_OPENLOOP))

typedef struct
{
    /* 电流环参数 */
    PID_Typedef_t Current_D; // (电流单环) PID 电流环 D 轴参数
    PID_Typedef_t Current_Q; // (电流单环) PID 电流环 Q 轴参数

    /* 转速环参数 */
    PID_Typedef_t Velocity; // (速度-电流双环)双 PID 速度外环参数

    /* 位置环参数 */
    PID_Typedef_t Position; // (位置-速度-电流三环)位置外环参数

    /* 滤波器参数 */
    LPF_Typedef_t LPF_D;       // (电流数据) 电机 D 轴滤波
    LPF_Typedef_t LPF_Q;       // (电流数据) 电机 Q 轴滤波
    LPF_Typedef_t LPF_encoder; // (速度数据) 速度信号滤波

    /* 锁相环参数 */
    PLL_Typedef_t PLL_encoder; // (PLL 锁相环)角度跟踪锁相环

#if IS_LTD_MODE
    LTD_Typedef_t LTD; // (最速控制) LTD 仿制效果，输入速度不突变
#endif                 // IS_LTD_MODE

} MOTOR_TRANSFER_Typedef_t;

typedef struct
{
    uint8_t Response; // 响应倍数参数

#if CONFIG_VELOCITY_FF
    float VelFF_Beta; // 转速环角频率->提高转速稳定
#endif
} MOTOR_VALUE_Typedef_t;

typedef struct
{
    float Real_MSpeed; // 实际机械角速度，单位 rad/s
    float Real_MAngle; // 实际机械角度，单位 rad
    float Real_ESpeed; // 实际电角速度，单位 rad/s
    float Real_EAngle; // 实际电角度，单位 rad，= 机械角度 × 极对数

    float Real_Offset; // 编码器零点偏置角，单位 rad
    float Real_Err;    // 实际角度误差，单位 rad
} MOTOR_ENCODER_Typedef_t;

typedef struct
{
    float Real_Id; // 实际 D 轴电流
    float Real_Iq; // 实际 Q 轴电流

    float Real_Ia; // 实际 A 相电流
    float Real_Ib; // 实际 B 相电流
    float Real_Ic; // 实际 C 相电流

    float Real_Ialpha; // 实际 α 轴电流
    float Real_Ibeta;  // 实际 β 轴电流

    float Final_Gain;        // 最终 ADC 电流采样增益，用于调整电流环输出
    int32_t Current_offset0; // 相线电流采样偏移量 0
    int32_t Current_offset1; // 相线电流采样偏移量 1
} MOTOR_CURRENT_Typedef_t;

typedef struct
{
    float Target_MSpeed; // 期望的机械角速度
    float Target_MAngle; // 期望的机械角度（真实世界角度）
    float Target_Id;     // 期望的 D 轴电流，单位 A
    float Target_Iq;     // 期望的 Q 轴电流，单位 A

    float Target_VF_Uq; // 期望的固定 Q 轴 Uq 电压，单位 V
    float Target_IF_Iq; // 期望的固定 Q 轴 Iq 电流，单位 A

    float Speed_in; // 速度环输入值
    float Ud_in;    // 输入 D 轴电压，单位 V
    float Uq_in;    // 输入 Q 轴电压，单位 V

    // ================= 修改线(上面可修改，下面为自动计算量) =================
    float Ualpha; // α 轴电压，单位 V
    float Ubeta;  // β 轴电压，单位 V

    float Da; // A 相占空比，0.0~1.0
    float Db; // B 相占空比，0.0~1.0
    float Dc; // C 相占空比，0.0~1.0

    float sine;   // 当前电角度的正弦值
    float cosine; // 当前电角度的余弦值

    float Real_Vbus; // 实时母线电压，单位 V
    float Real_Temp; // 驱动器实时温度，单位 ℃
} MOTOR_FOC_Typedef_t;

typedef struct
{
    IDENTIFY_Typedef_t identify; // 电机参数辨识结构体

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
    uint8_t PWM_Calc;           // PWM计算“标志位”
    uint8_t PWM_watchdog_limit; // PWM错误限幅（PWM计算不能中断错误太多次）
    uint8_t in_PWM_Calc_ISR;    // （互斥锁） 标记是否在PWM计算中断中
} MOTOR_FLAG_Typedef_t;

typedef struct
{
    uint8_t status; // 存储电机运行状态

    MOTOR_TRANSFER_Typedef_t transfer; // 传输参数
    MOTOR_VALUE_Typedef_t value;       // 标量参数与中间量参数

    MOTOR_ENCODER_Typedef_t encoder; // 编码器的参数
    MOTOR_CURRENT_Typedef_t current; // 电流的参数
    MOTOR_FOC_Typedef_t foc;         // FOC 控制的参数与状态
    MOTOR_QUANTIZE_Typedef_t motor;  // 电机与硬件量化参数
    TRANSCEIVE_Typedef_t transceive; // 发送数据与接收数据
    MOTOR_FLAG_Typedef_t flag;       // 电机状态标志位

    void (*Func_MotorStart)(void);           // 控制接口->启动电机
    void (*Func_MotorStop)(void);            // 控制接口->停止电机
    void (*Func_Set_Ud_In)(float);           // 控制接口->设置 D 轴电压
    void (*Func_Set_Uq_In)(float);           // 控制接口->设置 Q 轴电压
    void (*Func_Set_Target_Id)(float);       // 控制接口->设置目标 D 轴电流
    void (*Func_Set_Target_Iq)(float);       // 控制接口->设置目标 Q 轴电流
    void (*Func_Set_Target_MSpeed)(float);   // 控制接口->设置目标机械角速度
    void (*Func_Set_Target_MAngle)(float);   // 控制接口->设置目标机械角度
    void (*Func_Set_TxData)(uint8_t, float); // 控制接口->设置要打印的数据
} FengFOC_SYSTEM_Typedef_t;

extern FengFOC_SYSTEM_Typedef_t Feng; // 系统全局结构体

void FengFOC_HighPriority_Task(void);
void FengFOC_LowPriority_Task(void);
void FengFOC_Main_Task(void);

#endif

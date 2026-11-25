#ifndef __USERDATA_COMM_H__
#define __USERDATA_COMM_H__

#include "FengFOC.h"
#include "MT6701.h"

extern MT6701_SensorType mt6701;
extern volatile uint16_t adc1_raw_value[3];
extern volatile uint16_t adc2_raw_value;

/**
 * @brief 打印通道数据采集，填充 JustFloat 帧的各通道数值
 */
static inline void User_Usart_Tx(void)
{
    /* 状态机编号 */
    Feng.print.fdata[0] = (float)Feng.status;

    /* 电压链 dq -> ab */
    Feng.print.fdata[1] = Feng.foc.Ud_in;  // 输入 D 轴电压，V
    Feng.print.fdata[2] = Feng.foc.Uq_in;  // 输入 Q 轴电压，V
    Feng.print.fdata[3] = Feng.foc.Ualpha; // α 轴电压，V
    Feng.print.fdata[4] = Feng.foc.Ubeta;  // β 轴电压，V

    /* 三相占空比 */
    Feng.print.fdata[5] = Feng.foc.Da; // A 相占空比，0~1
    Feng.print.fdata[6] = Feng.foc.Db; // B 相占空比，0~1
    Feng.print.fdata[7] = Feng.foc.Dc; // C 相占空比，0~1

    /* 线电压，归一化（×VBUS 为实际电压） */
    Feng.print.fdata[8] = Feng.foc.Da - Feng.foc.Db; // 线电压 AB，归一化
    Feng.print.fdata[9] = Feng.foc.Db - Feng.foc.Dc; // 线电压 BC，归一化
    Feng.print.fdata[10] = Feng.foc.Dc - Feng.foc.Da; // 线电压 CA，归一化

    /* 调制分析量 */
    Feng.print.fdata[11] = Feng.foc.Uq_in / Feng.motor.VBUS;               // 调制比
    Feng.print.fdata[12] = Feng.foc.Da + Feng.foc.Db + Feng.foc.Dc - 1.5f; // 零序分量，0=无注入，3倍频三角=注入，削平=过调制

    /* ADC 电流采样值 */
    Feng.print.fdata[13] = Feng.current.Real_Ia; // A 相电流，A
    Feng.print.fdata[14] = Feng.current.Real_Ib; // B 相电流，A
    Feng.print.fdata[15] = Feng.current.Real_Ic; // C 相电流，A
    Feng.print.fdata[16] = Feng.foc.Real_Vbus;   // 实时母线电压，V

    /* 电流环 */
    Feng.print.fdata[17] = Feng.transfer.Current_D.output;   // 电流环 PID 原始输出，A
    Feng.print.fdata[18] = Feng.transfer.Current_D.integral; // 电流环积分项，A（调 Ki、看抗饱和）
    Feng.print.fdata[19] = Feng.transfer.Current_Q.output;   // 电流环 PID 原始输出，A
    Feng.print.fdata[20] = Feng.transfer.Current_Q.integral; // 电流环积分项，A（调 Ki、看抗饱和）
    Feng.print.fdata[21] = Feng.foc.Target_Iq;               // 目标 Q 轴电流
    Feng.print.fdata[22] = Feng.current.Real_Iq;             // 实际 Q 轴电流
    Feng.print.fdata[23] = Feng.foc.Target_Id;               // 目标 D 轴电流
    Feng.print.fdata[24] = Feng.current.Real_Id;             // 实际 D 轴电流

    /* 速度环 */
    Feng.print.fdata[25] = Feng.transfer.Velocity.output;   // 速度环 PID 原始输出，A
    Feng.print.fdata[26] = Feng.transfer.Velocity.integral; // 速度环积分项，A（调 Ki、看抗饱和）
    Feng.print.fdata[27] = Feng.foc.Target_MSpeed;          // 目标机械角速度，rad/s
    Feng.print.fdata[28] = Feng.encoder.Real_MSpeed;        // 实际机械角速度，rad/s

    /* 位置环 */
    Feng.print.fdata[29] = Feng.transfer.Position.output;   // 位置环 PID 原始输出，rad
    Feng.print.fdata[30] = Feng.transfer.Position.integral; // 位置环积分项，rad（调 Ki、看抗饱和）
    Feng.print.fdata[31] = Feng.foc.Target_MAngle;          // 目标机械角度，rad
    Feng.print.fdata[32] = Feng.encoder.Real_MAngle;        // 实际机械角度，rad
}

#endif
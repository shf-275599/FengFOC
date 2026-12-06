#ifndef __USERDATA_COMM_H__
#define __USERDATA_COMM_H__

#include "FengFOC.h"
#include <math.h>

/**
 * @brief 打印通道数据采集，填充 JustFloat 帧的各通道数值
 */
static inline void User_USART_JustFloat_ChannelData(void)
{
    /* 状态机编号 */
    Feng.transceive.tx.fdata[0] = (float)Feng.status;

    /* 位置环（外环，每组：目标 -> 实际 -> 误差 -> 输出 -> 积分） */
    Feng.transceive.tx.fdata[1] = Feng.foc.Target_MAngle;   // 目标机械角度，rad
    Feng.transceive.tx.fdata[2] = Feng.encoder.Real_MAngle; // 实际机械角度，rad
    Feng.transceive.tx.fdata[3] = fabsf(Feng.transfer.Position.target -
                                        Feng.transfer.Position.feedback); // 位置环当前误差，rad（目标−实际，看收敛残差）
    Feng.transceive.tx.fdata[4] = Feng.transfer.Position.output;          // 位置环 PID 原始输出，rad
    Feng.transceive.tx.fdata[5] = Feng.transfer.Position.integral;        // 位置环积分项，rad（调 Ki、看抗饱和）

    /* 速度环 */
    Feng.transceive.tx.fdata[6] = Feng.foc.Target_MSpeed;   // 目标机械角速度，rad/s
    Feng.transceive.tx.fdata[7] = Feng.encoder.Real_MSpeed; // 实际机械角速度，rad/s
    Feng.transceive.tx.fdata[8] = fabsf(Feng.transfer.Velocity.target -
                                        Feng.transfer.Velocity.feedback); // 速度环当前误差，rad/s（目标−实际，看跟踪精度）
    Feng.transceive.tx.fdata[9] = Feng.transfer.Velocity.output;          // 速度环 PID 原始输出，A
    Feng.transceive.tx.fdata[10] = Feng.transfer.Velocity.integral;       // 速度环积分项，rad/s（调 Ki、看抗饱和）

    /* 电流环 D 轴（内环） */
    Feng.transceive.tx.fdata[11] = Feng.foc.Target_Id;   // 目标 D 轴电流，A
    Feng.transceive.tx.fdata[12] = Feng.current.Real_Id; // 实际 D 轴电流，A
    Feng.transceive.tx.fdata[13] = fabsf(Feng.transfer.Current_D.target -
                                         Feng.transfer.Current_D.feedback); // 电流 D 轴环当前误差，A（目标−实际，看跟踪带宽）
    Feng.transceive.tx.fdata[14] = Feng.transfer.Current_D.output;          // 电流环 PID 原始输出，A
    Feng.transceive.tx.fdata[15] = Feng.transfer.Current_D.integral;        // 电流环积分项，A（调 Ki、看抗饱和）

    /* 电流环 Q 轴 */
    Feng.transceive.tx.fdata[16] = Feng.foc.Target_Iq;   // 目标 Q 轴电流，A
    Feng.transceive.tx.fdata[17] = Feng.current.Real_Iq; // 实际 Q 轴电流，A
    Feng.transceive.tx.fdata[18] = fabsf(Feng.transfer.Current_Q.target -
                                         Feng.transfer.Current_Q.feedback); // 电流 Q 轴环当前误差，A（目标−实际，看动态响应）
    Feng.transceive.tx.fdata[19] = Feng.transfer.Current_Q.output;          // 电流环 PID 原始输出，A
    Feng.transceive.tx.fdata[20] = Feng.transfer.Current_Q.integral;        // 电流环积分项，A（调 Ki、看抗饱和）

    /* 电压链 dq -> αβ */
    Feng.transceive.tx.fdata[21] = Feng.foc.Ud_in;  // 输入 D 轴电压，V
    Feng.transceive.tx.fdata[22] = Feng.foc.Uq_in;  // 输入 Q 轴电压，V
    Feng.transceive.tx.fdata[23] = Feng.foc.Ualpha; // α 轴电压，V
    Feng.transceive.tx.fdata[24] = Feng.foc.Ubeta;  // β 轴电压，V

    /* ADC 相电流采样与 Clark 中间量 */
    Feng.transceive.tx.fdata[25] = Feng.current.Real_Ia;     // A 相电流，A
    Feng.transceive.tx.fdata[26] = Feng.current.Real_Ib;     // B 相电流，A
    Feng.transceive.tx.fdata[27] = Feng.current.Real_Ic;     // C 相电流，A
    Feng.transceive.tx.fdata[28] = Feng.current.Real_Ialpha; // α 轴电流，A（Clark 中间量，调采样相序）
    Feng.transceive.tx.fdata[29] = Feng.current.Real_Ibeta;  // β 轴电流，A（Clark 中间量，调采样相序）

    /* 角度相位与标定记录 */
    Feng.transceive.tx.fdata[30] = Feng.encoder.Real_EAngle; // 电角度，rad（电流环相位/PLL 收敛判据）
    Feng.transceive.tx.fdata[31] = Feng.encoder.Real_ESpeed; // 电角速度，rad/s（电流前馈实际输入）
    Feng.transceive.tx.fdata[32] = Feng.encoder.Real_Offset; // 编码器零偏，rad（上电强拖标定结果）

    /* 调制与 PWM */
    Feng.transceive.tx.fdata[33] = Feng.foc.Da;                                    // A 相占空比，0~1
    Feng.transceive.tx.fdata[34] = Feng.foc.Db;                                    // B 相占空比，0~1
    Feng.transceive.tx.fdata[35] = Feng.foc.Dc;                                    // C 相占空比，0~1
    Feng.transceive.tx.fdata[36] = Feng.foc.Da - Feng.foc.Db;                      // AB 线电压，归一化（×VBUS 为实际电压）
    Feng.transceive.tx.fdata[37] = Feng.foc.Db - Feng.foc.Dc;                      // BC 线电压，归一化
    Feng.transceive.tx.fdata[38] = Feng.foc.Dc - Feng.foc.Da;                      // CA 线电压，归一化
    Feng.transceive.tx.fdata[39] = Feng.foc.Uq_in / Feng.motor.VBUS;               // 调制比
    Feng.transceive.tx.fdata[40] = Feng.foc.Da + Feng.foc.Db + Feng.foc.Dc - 1.5f; // 零序分量，0=无注入，3倍频三角=注入，削平=过调制

    /* 电源 */
    Feng.transceive.tx.fdata[41] = Feng.foc.Real_Vbus; // 实时母线电压，V

    /* 三环 PID 当前参数 */
    Feng.transceive.tx.fdata[42] = Feng.transfer.Position.Kp;  // 位置环 Kp
    Feng.transceive.tx.fdata[43] = Feng.transfer.Position.Ki;  // 位置环 Ki
    Feng.transceive.tx.fdata[44] = Feng.transfer.Position.Kd;  // 位置环 Kd
    Feng.transceive.tx.fdata[45] = Feng.transfer.Velocity.Kp;  // 速度环 Kp
    Feng.transceive.tx.fdata[46] = Feng.transfer.Velocity.Ki;  // 速度环 Ki
    Feng.transceive.tx.fdata[47] = Feng.transfer.Velocity.Kd;  // 速度环 Kd
    Feng.transceive.tx.fdata[48] = Feng.transfer.Current_D.Kp; // 电流 D 轴环 Kp
    Feng.transceive.tx.fdata[49] = Feng.transfer.Current_D.Ki; // 电流 D 轴环 Ki
    Feng.transceive.tx.fdata[50] = Feng.transfer.Current_D.Kd; // 电流 D 轴环 Kd
    Feng.transceive.tx.fdata[51] = Feng.transfer.Current_Q.Kp; // 电流 Q 轴环 Kp
    Feng.transceive.tx.fdata[52] = Feng.transfer.Current_Q.Ki; // 电流 Q 轴环 Ki
    Feng.transceive.tx.fdata[53] = Feng.transfer.Current_Q.Kd; // 电流 Q 轴环 Kd
}

#endif

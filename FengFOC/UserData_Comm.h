#ifndef __USERDATA_COMM_H__
#define __USERDATA_COMM_H__

#include "FengFOC.h"

/**
 * @brief 打印通道数据采集，填充 JustFloat 帧的各通道数值
 */
static inline void User_Usart_Tx(void)
{
    /* 目标值 */
    Feng.print.fdata[0] = Feng.foc.Target_MSpeed;                          // [0] 目标机械角速度，rad/s

    /* encoder 速度与角度 */
    Feng.print.fdata[1] = Feng.encoder.Real_MSpeed;                        // [1] 实际机械角速度，rad/s
    Feng.print.fdata[2] = Feng.encoder.Real_ESpeed;                        // [2] 实际电角速度，rad/s
    Feng.print.fdata[3] = Feng.encoder.Real_MAngle;                        // [3] 实际机械角度，rad
    Feng.print.fdata[4] = Feng.encoder.Real_EAngle;                        // [4] 实际电角度，rad

    /* 电压链 dq -> ab */
    Feng.print.fdata[5] = Feng.foc.Ud_in;                                  // [5] 输入 D 轴电压，V
    Feng.print.fdata[6] = Feng.foc.Uq_in;                                  // [6] 输入 Q 轴电压，V
    Feng.print.fdata[7] = Feng.foc.Ualpha;                                 // [7] α 轴电压，V
    Feng.print.fdata[8] = Feng.foc.Ubeta;                                  // [8] β 轴电压，V

    /* 三相占空比 */
    Feng.print.fdata[9] = Feng.foc.Du;                                     // [9] A 相占空比，0~1
    Feng.print.fdata[10] = Feng.foc.Dv;                                    // [10] B 相占空比，0~1
    Feng.print.fdata[11] = Feng.foc.Dw;                                    // [11] C 相占空比，0~1

    /* 线电压，归一化（×VBUS 为实际电压） */
    Feng.print.fdata[12] = Feng.foc.Du - Feng.foc.Dv;                      // [12] 线电压 AB，归一化
    Feng.print.fdata[13] = Feng.foc.Dv - Feng.foc.Dw;                      // [13] 线电压 BC，归一化
    Feng.print.fdata[14] = Feng.foc.Dw - Feng.foc.Du;                      // [14] 线电压 CA，归一化

    /* 调制分析量 */
    Feng.print.fdata[15] = Feng.foc.Uq_in / Feng.motor.VBUS;               // [15] 调制比，线性区上限 0.5(纯SPWM)/0.577(注入)
    Feng.print.fdata[16] = Feng.foc.Du + Feng.foc.Dv + Feng.foc.Dw - 1.5f; // [16] 零序分量，0=无注入，3倍频三角=注入，削平=过调制
}

#endif
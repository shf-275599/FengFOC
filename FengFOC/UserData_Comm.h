#ifndef __USERDATA_COMM_H__
#define __USERDATA_COMM_H__

#include "FengFOC.h"

/**
 * @brief 打印通道数据采集，填充 JustFloat 帧的各通道数值
 */
static inline void User_Usart_Tx(void)
{
    Feng.print.fdata[0] = Feng.encoder.Real_MSpeed;    // [0] 机械角速度（VF 时为虚拟给定）
    Feng.print.fdata[1] = Feng.foc.Ud_in;             // [1] 输入 D 轴电压
    Feng.print.fdata[2] = Feng.foc.Uq_in;             // [2] 输入 Q 轴电压
    Feng.print.fdata[3] = Feng.foc.Ualpha;            // [3] α 轴电压
    Feng.print.fdata[4] = Feng.foc.Ubeta;             // [4] β 轴电压
    Feng.print.fdata[5] = Feng.foc.Du;                // [5] A 相占空比
    Feng.print.fdata[6] = Feng.foc.Dv;                // [6] B 相占空比
    Feng.print.fdata[7] = Feng.foc.Dw;                // [7] C 相占空比
    Feng.print.fdata[8] = Feng.foc.Du - Feng.foc.Dv;  // [8] 线电压 AB，归一化（×VBUS 为实际电压）
    Feng.print.fdata[9] = Feng.foc.Dv - Feng.foc.Dw;  // [9] 线电压 BC，归一化
    Feng.print.fdata[10] = Feng.foc.Dw - Feng.foc.Du; // [10] 线电压 CA，归一化
}

#endif
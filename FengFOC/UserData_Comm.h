#ifndef __USERDATA_COMM_H__
#define __USERDATA_COMM_H__

#include "FengFOC.h"

/**
 * @brief 打印通道数据采集，填充 JustFloat 帧的各通道数值
 */
static inline void User_Usart_Tx(void)
{
    Feng.print.fdata[0] = Feng.encoder.Real_MSpeed;                        // 机械角速度
    Feng.print.fdata[1] = Feng.encoder.Real_ESpeed;                        // 电角速度
    Feng.print.fdata[2] = Feng.encoder.Real_MAngle;                        // 机械角度
    Feng.print.fdata[3] = Feng.encoder.Real_EAngle;                        // 电转角角度
    Feng.print.fdata[4] = Feng.foc.Ud_in;                                  // 输入 D 轴电压
    Feng.print.fdata[5] = Feng.foc.Uq_in;                                  // 输入 Q 轴电压
    Feng.print.fdata[6] = Feng.foc.Ualpha;                                 // α 轴电压
    Feng.print.fdata[7] = Feng.foc.Ubeta;                                  // β 轴电压
    Feng.print.fdata[8] = Feng.foc.Du;                                     // A 相占空比
    Feng.print.fdata[9] = Feng.foc.Dv;                                     // B 相占空比
    Feng.print.fdata[10] = Feng.foc.Dw;                                    // C 相占空比
    Feng.print.fdata[11] = Feng.foc.Du - Feng.foc.Dv;                      // 线电压 AB，归一化（×VBUS 为实际电压）
    Feng.print.fdata[12] = Feng.foc.Dv - Feng.foc.Dw;                      // 线电压 BC，归一化
    Feng.print.fdata[13] = Feng.foc.Dw - Feng.foc.Du;                      // 电压 CA，归一化
    Feng.print.fdata[14] = Feng.foc.Du + Feng.foc.Dv + Feng.foc.Dw - 1.5f; // 零序分量
}

#endif
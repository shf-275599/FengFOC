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
    /* 目标值 */
    Feng.print.fdata[0] = Feng.foc.Target_MSpeed; // 目标机械角速度，rad/s

    /* encoder 速度与角度 */
    Feng.print.fdata[1] = Feng.encoder.Real_MSpeed; // 实际机械角速度，rad/s
    Feng.print.fdata[2] = Feng.encoder.Real_ESpeed; // 实际电角速度，rad/s
    Feng.print.fdata[3] = Feng.encoder.Real_MAngle; // 实际机械角度，rad
    Feng.print.fdata[4] = Feng.encoder.Real_EAngle; // 实际电角度，rad

    /* 电压链 dq -> ab */
    Feng.print.fdata[5] = Feng.foc.Ud_in;  // 输入 D 轴电压，V
    Feng.print.fdata[6] = Feng.foc.Uq_in;  // 输入 Q 轴电压，V
    Feng.print.fdata[7] = Feng.foc.Ualpha; // α 轴电压，V
    Feng.print.fdata[8] = Feng.foc.Ubeta;  // β 轴电压，V

    /* 三相占空比 */
    Feng.print.fdata[9] = Feng.foc.Du;  // A 相占空比，0~1
    Feng.print.fdata[10] = Feng.foc.Dv; // B 相占空比，0~1
    Feng.print.fdata[11] = Feng.foc.Dw; // C 相占空比，0~1

    /* 线电压，归一化（×VBUS 为实际电压） */
    Feng.print.fdata[12] = Feng.foc.Du - Feng.foc.Dv; // 线电压 AB，归一化
    Feng.print.fdata[13] = Feng.foc.Dv - Feng.foc.Dw; // 线电压 BC，归一化
    Feng.print.fdata[14] = Feng.foc.Dw - Feng.foc.Du; // 线电压 CA，归一化

    /* 调制分析量 */
    Feng.print.fdata[15] = Feng.foc.Uq_in / Feng.motor.VBUS;               // 调制比
    Feng.print.fdata[16] = Feng.foc.Du + Feng.foc.Dv + Feng.foc.Dw - 1.5f; // 零序分量，0=无注入，3倍频三角=注入，削平=过调制

    Feng.print.fdata[17] = MT6701_GetAngle(); // MT6701 实测机械角度，rad [0,2π)

    Feng.print.fdata[18] = (float)((adc1_raw_value[0] - 2048.0f) * 3.3f / 4096.0f) / (0.005f * 50.0f);
    Feng.print.fdata[19] = (float)((adc1_raw_value[1] - 2048.0f) * 3.3f / 4096.0f) / (0.005f * 50.0f);
    Feng.print.fdata[20] = (float)((adc1_raw_value[2] - 2048.0f) * 3.3f / 4096.0f) / (0.005f * 50.0f);
    Feng.print.fdata[21] = (float)(adc2_raw_value * 16.0f * 3.3f / 4096.0f);
}

#endif
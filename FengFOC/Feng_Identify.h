#ifndef __FENG_IDENTIFY_H
#define __FENG_IDENTIFY_H

/* FengFOC配置文件声明 */
#include "Feng_Config.h"

typedef struct
{
    float Input_Id;  // D轴电流数值
    float Input_Iq;  // Q轴电流数值
    float Input_We;  // 电机电子角速度
    float Output_Ud; // D轴电压给定
    float Output_Uq; // Q轴电压给定

    float Set_Uh;    // 轴向电压幅值->电阻电感测量
    float Set_Us;    // Q轴电压的幅值->仅磁链测量
    float Set_Delay; // 延时函数的时间->单位ms毫秒

    float Current_h; // 单位幅值下记录的电流
    uint32_t Time;   // 电流上升时间
    uint8_t Step;    // 电机参数辨识的标志位
    /* Step：0 空闲，1 阻塞式辨识进行中，2 逐周期辨识进行中，3 结束 */
} IDENTIFY_RUN_Typedef_t;

typedef struct
{
    IDENTIFY_RUN_Typedef_t run; // 永磁同步电机运算数据

    float Rs; // 相线电阻
    float Ld; // D轴电感
    float Lq; // Q轴电感

    float Flux; // 电机磁链
    float B;    // 粘性阻尼
    float J;    // 转动惯量
} IDENTIFY_Typedef_t;

void Identify_Rs_Offline(IDENTIFY_Typedef_t *identify);
void Identify_Flux_Offline(IDENTIFY_Typedef_t *identify);
void Identify_Ls_Offline(IDENTIFY_Typedef_t *identify);

#endif // FENG_IDENTIFY_H

#ifndef __FENG_PID_H__
#define __FENG_PID_H__

#include "Feng_Config.h"

typedef struct
{
    /* ---- 参数区 ---- */
    float Kp, Ki, Kd; // 三个增益
    float T;          // Δt 控制周期(s)，20kHz 填 5e-5f
    float Wc;         // 微分低通截止角频率(rad/s)，不用Kd则随便填

    /* ---- 预计算系数 ---- */
    float I_num; // = T·Ki/2          （梯形积分增量）
    float D_b0;  // = 2·Kd·Wc/(2+T·Wc) （微分差分系数）
    float D_a1;  // = (2−T·Wc)/(2+T·Wc)（微分递归系数）

    /* ---- 状态区 ---- */
    float integral; // 积分项输出（已含Ki，量纲=输出量纲）
    float e_prev;   // e(k−1)
    float d_prev;   // Do(k−1)
    uint8_t frozen; // 积分冻结标志

    /* ---- 输入输出 ---- */
    float target, feedback, output;
    float OutMax, OutMin; // 输出限幅
    float IntMax, IntMin; // 积分限幅（量纲=输出，如伏特/安培）
} PID_Typedef_t;

void PID_Init(PID_Typedef_t *pid);
void PID_Task(PID_Typedef_t *pid);

#endif
#include "Feng_PID.h"

void PID_Init(PID_Typedef_t *pid)
{
    pid->integral = 0.0f; // Σe 从零开始累加
    pid->e_prev = 0.0f;   // 还没有"上一拍"，按 0 处理
    pid->target = 0.0f;
    pid->feedback = 0.0f;
    pid->output = 0.0f;
}

void PID_Loop(PID_Typedef_t *pid)
{
    /* 计算误差：e(k) = 目标 − 反馈 */
    float e = pid->target - pid->feedback;

    /* 累加误差：Σe(j)，把每一拍历史误差累加（积分项） */
    pid->integral += e;

    /* 积分限幅：不限制的话 Σe 会无限增大（积分饱和），
   电机堵转时积分攒到巨大，恢复后要"还债"很久才能回到正常 */
    if (pid->integral > pid->IntMax)
        pid->integral = pid->IntMax;
    if (pid->integral < pid->IntMin)
        pid->integral = pid->IntMin;

    /* 计算误差变化率（微分项） */
    float deriv = (e - pid->e_prev) / pid->T;

    /* 合成：C = P + I + D */
    pid->output = pid->Kp * e +
                  pid->Ki * pid->integral +
                  pid->Kd * deriv;

    /* 输出限幅：输出是电压/电流给定，不能超过物理极限 */
    if (pid->output > pid->OutMax)
        pid->output = pid->OutMax;
    if (pid->output < pid->OutMin)
        pid->output = pid->OutMin;

    /* 更新上一误差：e(k−1) = e(k)（下一次循环用） */
    pid->e_prev = e;
}

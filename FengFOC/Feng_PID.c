#include "Feng_PID.h"

void PID_Init(PID_Typedef_t *pid)
{
    /* 系数只算一次：用 double 中间量提高精度，存回 float
       （这是 SguanFOC 的好习惯，值得学） */
    double T = (double)pid->T;
    double Wc = (double)pid->Wc;

    /* I：梯形积分增量 = T·Ki/2 */
    pid->I_num = (float)(T * (double)pid->Ki / 2.0);

    /* D：Kd·Wc·s/(s+Wc) 的 Tustin 离散系数 */
    pid->D_b0 = (float)(2.0 * (double)pid->Kd * Wc / (2.0 + T * Wc)); // 差分项系数
    pid->D_a1 = (float)((2.0 - T * Wc) / (2.0 + T * Wc));             // 递归项系数，0 < a1 < 1

    /* 状态清零 */
    pid->integral = 0.0f;
    pid->e_prev = 0.0f;
    pid->d_prev = 0.0f;
    pid->frozen = 0;
    pid->target = pid->feedback = pid->output = 0.0f;
}

void PID_Task(PID_Typedef_t *pid)
{
    /* 计算误差：e(k) = 目标 − 反馈 */
    float e = pid->target - pid->feedback;

    float p_out = pid->Kp * e;

    /* ---------- I 项：梯形积分 + 冻结式抗饱和 ---------- */
    float i_out = 0.0f;
    if (pid->Ki != 0.0f)
    {
        if (pid->frozen)
        {
            /* 解冻条件：误差与积分反号（想往回走），或回到带内 */
            if ((e * pid->integral < 0.0f) ||
                (pid->integral < pid->IntMax && pid->integral > pid->IntMin))
            {
                pid->frozen = 0;
            }
        }
        else
        {
            /* 梯形积分：本拍增量 = (T·Ki/2)·(e(k)+e(k−1))，相对原矩形积分可提高精度 */
            pid->integral += pid->I_num * (e + pid->e_prev);
            /* 积分限幅：积分冻结标志 */
            if (pid->integral > pid->IntMax)
            {
                pid->integral = pid->IntMax;
                pid->frozen = 1;
            }
            else if (pid->integral < pid->IntMin)
            {
                pid->integral = pid->IntMin;
                pid->frozen = 1;
            }
        }
        i_out = pid->integral;
    }

    /* ---------- D 项：一阶低通微分 ---------- */
    /* Do(k) = b0·(e(k) − e(k−1)) + a1·Do(k−1) */
    float d_out = 0.0f;
    if (pid->Kd != 0.0f)
    {
        d_out = pid->D_b0 * (e - pid->e_prev) +
                pid->D_a1 * pid->d_prev;

        pid->d_prev = d_out; // 存给下一拍当 Do(k−1)
    }

    /* ---------- 合成：C = P + I + D ---------- */
    pid->output = p_out + i_out + d_out;

    /* 输出限幅：输出是电压/电流给定，不能超过物理极限 */
    if (pid->output > pid->OutMax)
        pid->output = pid->OutMax;
    if (pid->output < pid->OutMin)
        pid->output = pid->OutMin;

    /* ---------- 历史更新 ---------- */
    pid->e_prev = e;
}

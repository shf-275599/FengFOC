#ifndef __FENG_PID_H__
#define __FENG_PID_H__

#include "Feng_config.h"

typedef struct {
    /* ---- 参数区：调参时改这里 ---- */
    float Kp;             // 比例增益
    float Ki;             // 积分增益
    float Kd;             // 微分增益
    float T;              // Δt，控制周期（秒），如 20kHz 填 5e-5f

    /* ---- 状态区：每拍会被读写的记忆 ---- */
    float integral;       // Σe(j)，误差累加和
    float e_prev;         // e(k−1)，上拍误差

    /* ---- 输入输出区：每拍喂进来、算出去 ---- */
    float target;         // 目标值（期望）
    float feedback;       // 反馈值（实际测量）
    float output;         // C，控制器输出

    /* ---- 保护区（可选，防止失控） ---- */
    float OutMax, OutMin; // 输出限幅
    float IntMax, IntMin; // 积分限幅
} PID_Typedef_t;

#endif
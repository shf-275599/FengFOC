#include "Feng_vf.h"

void FengFOC_VF_Loop(float *u_q, float *target_vf_uq, float *target_speed, uint8_t *poles, float *theta)
{
    float speed;

    /* 压频曲线：起始 1/3 + 线性 2/3，Target_Speed=28.6（机械）时满压 */
    *u_q = *target_vf_uq * (1.0f / 3.0f) + *target_vf_uq * (2.0f / 3.0f) * (*target_speed * (float)*poles / 200.0f);

    /* 虚拟角度积分：电角速度 = 机械角速度 × 极对数，除 20000 是高频环周期 */
    speed = *target_speed; // 无斜坡，直接跟随，打印观察用
    *theta += speed * (float)*poles * (1.0f / 20000.0f);
    if (*theta > FengFOC_2PI)
    {
        *theta -= FengFOC_2PI;
    }
}
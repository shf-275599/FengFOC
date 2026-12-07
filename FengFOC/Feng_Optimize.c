#include "Feng_Optimize.h"

void DeadZone_Task(float *Da, float *Db, float *Dc,
                   float Id, float Iq, float Theta_E)
{
    /* 斜坡过渡半宽 θt：|sin(φz-θi)| ≥ sin(θt) 为满补偿区，带内线性过渡 */
    /* θt 编译期常量，不得为 0 */
    static float sin_t = 0.0f;
    if (sin_t == 0.0f)
    {
        sin_t = Value_Sin(CONFIG_DEADZONE_THETA_T); // 只算一次
    }

    float Theta_I = Theta_E + Value_Atan2(Iq, Id);
    float Compensate = Define_DeadZone_Td / (float)PMSM_RUN_T;

    /* 每相电流过零角 φz（对应六扇区表：A:90°/270°、B:210°/30°、C:330°/150°）*/
    /* sin(φz-θi) 与该相电流同号，一个电周期天然覆盖该相两个过零点 */
    /* A 相 sin(90°-θi)=cos(θi) ∝ ia，*Dx += Comp·… 即"少的加回、多的减掉" */
    float sin_a = Value_Sin(Value_PI / 2.0f - Theta_I) / sin_t;
    float sin_b = Value_Sin(7.0f * Value_PI / 6.0f - Theta_I) / sin_t;
    float sin_c = Value_Sin(11.0f * Value_PI / 6.0f - Theta_I) / sin_t;

    /* 饱和到 ±1 → 梯形波形状（正常补偿区恒 ±Δd，斜坡区线性） */
    Value_Limit(&sin_a, 1.0f, -1.0f);
    Value_Limit(&sin_b, 1.0f, -1.0f);
    Value_Limit(&sin_c, 1.0f, -1.0f);

    *Da += Compensate * sin_a;
    *Db += Compensate * sin_b;
    *Dc += Compensate * sin_c;
}
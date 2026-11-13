#ifndef __FOC_H__
#define __FOC_H__

/**
 * @brief SPWM 数据结构体定义
 * @struct {FOC_MOTOR_SPWM_Typedef_t}
 */
typedef struct
{
    float theta; // 角度，单位 rad
    float alpha; // alpha 轴电压，单位 V
    float beta;  // beta 轴电压，单位 V
    float ua;    // A 相输出电压（中心化后），单位 V
    float ub;    // B 相输出电压（中心化后），单位 V
    float uc;    // C 相输出电压（中心化后），单位 V
    float ccr_a; // A 相比较值，范围 0~SPWM_ARR
    float ccr_b; // B 相比较值，范围 0~SPWM_ARR
    float ccr_c; // C 相比较值，范围 0~SPWM_ARR
} FOC_MOTOR_SPWM_Typedef_t;

extern FOC_MOTOR_SPWM_Typedef_t motor_spwm;

void FOC_Main_Loop(void);

#endif

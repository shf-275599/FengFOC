#ifndef __FOC_H__
#define __FOC_H__

#include "main.h"

#include "foc_spwm.h"
#include "foc_print.h"

#define MOTOR_POWER 12.0f

/**
 * @brief SPWM 数据结构体定义
 * @struct {FOC_SPWM_Typedef_t}
 */
typedef struct
{
    float theta;      // 电角度，单位 rad
    float u_d;        // d 轴电压，单位 V
    float u_q;        // q 轴电压，单位 V
    float u_alpha;    // α 轴电压，单位 V，反 Park 输出
    float u_beta;     // β 轴电压，单位 V
    float u_a;        // A 相电压，单位 V， 反 Clarke 输出
    float u_b;        // B 相电压，单位 V
    float u_c;        // C 相电压，单位 V
    float duty_a;     // A 相 PWM 占空比，0.0~1.0，SPWM 输出
    float duty_b;     // B 相 PWM 占空比，0.0~1.0
    float duty_c;     // C 相 PWM 占空比，0.0~1.0
    uint32_t pwm_arr; // 实际 PWM ARR 值，满占空比
} FOC_SPWM_Typedef_t;

typedef struct
{
    FOC_SPWM_Typedef_t spwm;
    FOC_PRINT_Typedef_t print;
} FOC_SYSTEM_Typedef_t;

extern FOC_SYSTEM_Typedef_t foc;

void FOC_HighPriority_Loop(void);
void FOC_LowPriority_Loop(void);
void FOC_Main_Loop(void);

#endif

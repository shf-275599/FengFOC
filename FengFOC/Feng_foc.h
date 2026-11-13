#ifndef __FOC_H__
#define __FOC_H__

#include "main.h"

#include "Feng_spwm.h"
#include "Feng_print.h"

#define MOTOR_POWER 12.0f

typedef struct
{
    uint8_t Poles;
    float VBUS;

    int8_t Motor_Dir;
    int8_t Encoder_Dir;
    int8_t PWM_Dir;
    uint32_t Duty;

    int8_t Current_Dir0;
    int8_t Current_Dir1;
    uint8_t Current_Num;
    uint32_t ADC_Precision;
    float Amplifier;
    float MCU_Voltage;
    float Sampling_Rs;
} FOC_MOTOR_Typedef_t;

typedef struct
{
    float Target_Speed;
    float Target_Pos;
    float Target_Id;
    float Target_Iq;

    float Target_Vf_Uq;
    float Target_Vq_Id;

    float Speed;
    float Ud;
    float Uq;

    float Ualpha;
    float Ubeta;

    float Du; // a
    float Dv; // b
    float Dw; // c

    float sine;
    float cosine;

    float Real_Vbus;
    float Real_Temp;
} FOC_PARAM_Typedef_t;

typedef struct
{
    FOC_PARAM_Typedef_t foc;   // 【有参数设计】foc控制的参数
    FOC_MOTOR_Typedef_t motor; // 【有参数设计】motor电机参数量化
    FOC_PRINT_Typedef_t print;
} FOC_SYSTEM_Typedef_t;

extern FOC_SYSTEM_Typedef_t foc_sys;

void FOC_HighPriority_Loop(void);
void FOC_LowPriority_Loop(void);
void FOC_Main_Loop(void);

#endif

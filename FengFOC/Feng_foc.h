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
    uint32_t PWM_ARR;

    int8_t Current_Dir0;
    int8_t Current_Dir1;
    uint8_t Current_Num;
    uint32_t ADC_Precision;
    
    float Amplifier;
    float MCU_Voltage;
    float Sampling_Rs;
} MOTOR_QUANTIZE_Typedef_t;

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

    float Du; 
    float Dv; 
    float Dw; 

    float sine;
    float cosine;

    float Real_Vbus;
    float Real_Temp;
} MOTOR_FOC_Typedef_t;

typedef struct
{
    MOTOR_FOC_Typedef_t foc;   // 【有参数设计】foc控制的参数
    MOTOR_QUANTIZE_Typedef_t motor; // 【有参数设计】motor电机参数量化
    Feng_PRINT_Typedef_t print;
} FengFOC_SYSTEM_Typedef_t;

extern FengFOC_SYSTEM_Typedef_t Feng;

void FOC_HighPriority_Loop(void);
void FOC_LowPriority_Loop(void);
void FOC_Main_Loop(void);

#endif

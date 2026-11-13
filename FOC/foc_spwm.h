#ifndef __FOC_SPWM_H__
#define __FOC_SPWM_H__

#include "main.h"
#include "tim.h"

#define SPWM_POWER 12.0f
#define SPWM_ARR (htim1.Instance->ARR + 1)

#define A_H_SET_PWM(x) (htim1.Instance->CCR1 = x)
#define B_H_SET_PWM(x) (htim1.Instance->CCR2 = x)
#define C_H_SET_PWM(x) (htim1.Instance->CCR3 = x)
#define A_L_SET_PWM(x) (x)
#define B_L_SET_PWM(x) (x)
#define C_L_SET_PWM(x) (x)

void FOC_BipolarSPWM(float d, float q, float theta);

#endif
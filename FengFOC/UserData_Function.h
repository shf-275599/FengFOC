#ifndef __FOC_USER_FUNCTION_H__
#define __FOC_USER_FUNCTION_H__

#include "UserData_Config.h"

#include "Feng_foc.h"
#include "main.h"
#include "tim.h"
#include "usart.h"

static inline void User_Motor_Init(FOC_SYSTEM_Typedef_t *user)
{
    user->foc.Target_Speed = 0.0f;
    user->foc.Target_Pos = 0.0f;
    user->foc.Target_Id = 0.0f;
    user->foc.Target_Iq = 0.0f;
    user->foc.Target_Vf_Uq = 0.0f;
    user->foc.Target_Vf_Uq = 0.0f;
    user->foc.Target_Vq_Id = 0.0f;
    user->foc.Speed = 0.0f;
    user->foc.Ud = 0.0f;
    user->foc.Uq = 0.0f;
    user->foc.Ualpha = 0.0f;
    user->foc.Ubeta = 0.0f;
    user->foc.Du = 0.0f;
    user->foc.Dv = 0.0f;
    user->foc.Dw = 0.0f;
    user->foc.sine = 0.0f;
    user->foc.cosine = 0.0f;
    user->foc.Real_Vbus = 0.0f;
    user->foc.Real_Temp = 0.0f;

    user->motor.Duty = 100 - 1;
}

static inline void User_PwmDuty_Set(uint32_t duty_a,
                                    uint32_t duty_b,
                                    uint32_t duty_c)
{
    htim1.Instance->CCR1 = duty_a;
    htim1.Instance->CCR2 = duty_b;
    htim1.Instance->CCR3 = duty_c;
}

static inline void User_CommInterfaceSet(uint8_t *ch, uint16_t size)
{
    HAL_UART_Transmit(&huart3, ch, size, 0xFFFFU);
}

#endif
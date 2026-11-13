#include "app_timer.h"
#include "foc.h"

extern uint8_t theta_get_flag;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1)
    {
        theta_get_flag = 1;
        foc.spwm.theta += 0.01f;
        if (foc.spwm.theta > 2.0f * 3.1415926f)
        {
            foc.spwm.theta -= 2.0f * 3.1415926f;
        }
        FOC_HighPriority_Loop();
    }
}

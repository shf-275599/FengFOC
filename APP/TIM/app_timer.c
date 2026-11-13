#include "app_timer.h"
#include "foc_math.h"

extern uint8_t theta_get_flag;
extern float theta;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1)
    {
        theta_get_flag = 1;
        theta += 0.01f;
        if (theta > 2.0f * FOC_PI)
        {
            theta -= 2.0f * FOC_PI;
        }
    }
}

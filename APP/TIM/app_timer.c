#include "app_timer.h"
#include "FengFOC.h"

extern volatile uint8_t theta_get_flag;
extern float theta;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1)
    {
        theta_get_flag = 1;
        theta += 0.01f;
        if (theta > FengFOC_2PI)
        {
            theta -= FengFOC_2PI;
        }
        FengFOC_HighPriority_Loop();
    }
}

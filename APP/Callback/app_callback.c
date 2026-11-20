#include "app_callback.h"
#include "FengFOC.h"

extern volatile uint8_t theta_get_flag;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1)
    {
        theta_get_flag = 1;
        FengFOC_HighPriority_Loop();
    }
    else if (htim->Instance == TIM2)
    {
        FengFOC_LowPriority_Loop();
    }
}

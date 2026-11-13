#include "app_timer.h"
#include <stdio.h>
#include <math.h>
#include "mylog.h"
#include "foc_math.h"
#include "foc_spwm.h"

static float d = 0.0f, q = 3.0f, theta = 0.0f;


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1)
    {
        FOC_BipolarSPWM(d, q, theta);
        theta += 0.01f;
        if (theta > 2.0f * FOC_PI)
        {
            theta -= 2.0f * FOC_PI;
        }
    }
}

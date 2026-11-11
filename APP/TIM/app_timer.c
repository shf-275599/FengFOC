#include "app_timer.h"
#include <stdio.h>
#include <math.h>
#include "mylog.h"
#include "foc.h"

#define p 3.1415926f

static float alpha, beta, d, q;
static float Ia, Ib, Ic;
static float theta;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1)
    {
        /* 生成三相电流 */
        Ia = 1 * cosf(theta);
        Ib = 1 * cosf(theta - (2.0f * p / 3.0f));
        Ic = 1 * cosf(theta + (2.0f * p / 3.0f));
        /* 克拉克变换，将三相电流转换为 alpha-beta 坐标系 */
        FOC_Clark(&alpha, &beta, Ia, Ib, Ic);
        /* 帕克变换，将 alpha-beta 坐标系转换为 d-q 坐标系 */
        FOC_Park(&d, &q, alpha, beta, theta);
        printf("%f, %f, %f, %f, %f, %f, %f, %f\r\n",
               d + 5, q + 5,
               alpha + 3, beta + 3,
               Ia, Ib, Ic, theta);
        theta += 0.1f;
        if (theta > 2.0f * p)
        {
            theta -= 2.0f * p;
        }
    }
}

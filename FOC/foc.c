#include "foc.h"
#include "foc_spwm.h"

static float d = 0.0f, q = 3.0f;
extern float theta;
extern uint8_t theta_get_flag;

void FOC_Main_Loop(void)
{
    if (theta_get_flag)
    {
        theta_get_flag = 0;
        FOC_BipolarSPWM(d, q, theta);
    }
    
}
#ifndef __FENGFOC_SPWM_H__
#define __FENGFOC_SPWM_H__

#include "Feng_config.h"

void FengFOC_BipolarSPWM(float u_alpha, float u_beta,
                     float *u_a, float *u_b, float *u_c);

#endif
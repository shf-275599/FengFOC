#ifndef __FENG_SVPWM_H__
#define __FENG_SVPWM_H__

#include "Feng_Config.h"

void FengFOC_SVPWM(float u_alpha, float u_beta,
                   float *d_a, float *d_b, float *d_c);

#endif

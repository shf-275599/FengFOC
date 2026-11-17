#ifndef __FENG_SVPWM_H__
#define __FENG_SVPWM_H__

#include "Feng_config.h"

void FengFOC_SVPWM(float u_alpha, float u_beta,
                   float *d_u, float *d_v, float *d_w);

#endif

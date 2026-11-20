#ifndef __FENGFOC_SPWM_H__
#define __FENGFOC_SPWM_H__

#include "Feng_config.h"

void FengFOC_SPWM(float u_alpha, float u_beta,
                  float *d_a, float *d_b, float *d_c);

#endif
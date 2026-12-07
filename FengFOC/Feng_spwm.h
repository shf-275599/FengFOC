#ifndef __FENGFOC_SPWM_H__
#define __FENGFOC_SPWM_H__

#include "Feng_Config.h"

#define SPWM_NO_INJECT 0U              // 不注入
#define SPWM_ZERO_INJECT 1U            // 零序注入
#define SPWM_TRIPLE_HARMONIC_INJECT 2U // 三倍频谐波注入

void FengFOC_SPWM(float u_alpha, float u_beta,
                  float *d_a, float *d_b, float *d_c);

#endif
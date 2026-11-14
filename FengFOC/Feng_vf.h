#ifndef __FENGFOC_VF_H__
#define __FENGFOC_VF_H__

#include "Feng_config.h"

void FengFOC_VF_Loop(float *u_q, float *target_vf_uq, float *target_speed, uint8_t *poles, float *theta);

#endif
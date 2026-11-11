#ifndef __FOC_H__
#define __FOC_H__

#include "main.h"

void FOC_Clark(float *alpha, float *beta,
               float Ia, float Ib, float Ic);
void FOC_Park(float *d, float *q,
              float alpha, float beta,
              float theta);

#endif
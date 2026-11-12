#ifndef __FOC_MATH_H__
#define __FOC_MATH_H__

#include "main.h"

void FOC_Clark(float *alpha, float *beta, float Ia, float Ib, float Ic);
void FOC_InverseClark(float *a, float *b, float *c, float alpha, float beta);
void FOC_Park(float *d, float *q, float alpha, float beta, float theta);
void FOC_InversePark(float *alpha, float *beta, float d, float q, float theta);

#endif
#ifndef __FOC_MATH_H__
#define __FOC_MATH_H__

#include "main.h"

#define FOC_PI 3.141592653589793f         // π
#define FOC_PI_2 1.570796326794896f       // π/2
#define FOC_2PI 6.283185307179586f        // 2π
#define FOC_INV_SQRT3 0.5773502691896257f // 1/√3
#define FOC_SQRT3 1.7320508075688772f     // √3
#define FOC_SQRT3_2 0.8660254037844386f   // √3/2
#define FOC_2_SQRT2 2.8284271247461903f   // 2√2
#define FOC_INV_ln20 0.3338082006953340f  // 1/ln(20)
#define FOC_N_INF 0xFF800000              // -∞

void FOC_Clark(float *alpha, float *beta, float ia, float ib, float ic);
void FOC_InverseClark(float *a, float *b, float *c, float alpha, float beta);
void FOC_Park(float *d, float *q, float alpha, float beta, float sine, float cosine);
void FOC_InversePark(float *alpha, float *beta, float d, float q, float sine, float cosine);
void FOC_SinCos(float theta, float *sine, float *cosine);

#endif
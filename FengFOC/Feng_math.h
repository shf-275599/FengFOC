#ifndef __FENGFOC_MATH_H__
#define __FENGFOC_MATH_H__

#include <stdint.h>
#include <stdio.h>

#define FengFOC_PI 3.141592653589793f         // π
#define FengFOC_PI_2 1.570796326794896f       // π/2
#define FengFOC_2PI 6.283185307179586f        // 2π
#define FengFOC_INV_SQRT3 0.5773502691896257f // 1/√3
#define FengFOC_SQRT3 1.7320508075688772f     // √3
#define FengFOC_SQRT3_2 0.8660254037844386f   // √3/2
#define FengFOC_2_SQRT2 2.8284271247461903f   // 2√2
#define FengFOC_INV_ln20 0.3338082006953340f  // 1/ln(20)
#define FengFOC_N_INF 0xFF800000              // -∞

void FengFOC_Clark(float u_a, float u_b, float u_c, float *alpha, float *beta);
void FengFOC_InverseClark(float alpha, float beta, float *u_a, float *u_b, float *u_c);
void FengFOC_Park(float u_alpha, float u_beta, float sine, float cosine, float *u_d, float *u_q);
void FengFOC_InversePark(float u_d, float u_q, float sine, float cosine, float *u_alpha, float *u_beta);
void FengFOC_FastSinCos(float theta, float *sine, float *cosine);
void FengFOC_Rad_Integral(float Input, float Last_in, float T, float *Output);
float FengFOC_Normalize(float angle);
void FengFOC_Rad_Loop(float Input, float Last_in, float T, float *Output);
void FengFOC_Limit(float *val, float max, float min);
int8_t Value_set(int8_t val, int8_t max, int8_t min);

#endif
#ifndef __FENGFOC_MATH_H__
#define __FENGFOC_MATH_H__

#include <stdint.h>
#include <stdio.h>

#define Value_PI 3.141592653589793f         // π
#define Value_PI_2 1.570796326794896f       // π/2
#define Value_2PI 6.283185307179586f        // 2π
#define Value_INV_SQRT3 0.5773502691896258f // 1/√3
#define Value_SQRT3 1.7320508075688772f     // √3
#define Value_SQRT3_2 0.8660254037844386f   // √3/2
#define Value_2_SQRT2 2.8284271247461903f   // 2√2
#define Value_INV_ln20 0.3338082006953340f  // 1/ln(20)
#define Value_N_INF 0xFF800000              // -∞

void Clark(float u_a, float u_b, float u_c, float *alpha, float *beta);
void InverseClark(float alpha, float beta, float *u_a, float *u_b, float *u_c);
void Park(float u_alpha, float u_beta, float sine, float cosine, float *u_d, float *u_q);
void InversePark(float u_d, float u_q, float sine, float cosine, float *u_alpha, float *u_beta);
void FastSinCos(float theta, float *sine, float *cosine);
float Value_Sin(float theta);
float Value_Cos(float theta);
float Value_Tan(float theta);
float Value_Atan2(float y, float x);
void Value_Rad_Integral(float Input, float Last_in, float T, float *Output);
float Value_Normalize(float angle);
void Value_Rad_Task(float Input, float Last_in, float T, float *Output);
void Value_Limit(float *val, float max, float min);
void Value_Vector_Limit(float *u_alpha, float *u_beta, float max); // 矢量模长限幅，保角度截幅
int8_t Value_Set(int8_t val, int8_t max, int8_t min);              // 参数顺序 (值, 上限, 下限)，越界返回 0
void Value_Correct(float *angle, float error);

#endif

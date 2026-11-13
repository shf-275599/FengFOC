#ifndef __FOC_MATH_H__
#define __FOC_MATH_H__

#define FOC_PI 3.141592653589793f         // π
#define FOC_PI_2 1.570796326794896f       // π/2
#define FOC_2PI 6.283185307179586f        // 2π
#define FOC_INV_SQRT3 0.5773502691896257f // 1/√3
#define FOC_SQRT3 1.7320508075688772f     // √3
#define FOC_SQRT3_2 0.8660254037844386f   // √3/2
#define FOC_2_SQRT2 2.8284271247461903f   // 2√2
#define FOC_INV_ln20 0.3338082006953340f  // 1/ln(20)
#define FOC_N_INF 0xFF800000              // -∞

void FOC_Clark(float u_a, float u_b, float u_c, float *alpha, float *beta);
void FOC_InverseClark(float alpha, float beta, float *u_a, float *u_b, float *u_c);
void FOC_Park(float u_alpha, float u_beta, float sine, float cosine, float *u_d, float *u_q);
void FOC_InversePark(float u_d, float u_q, float sine, float cosine, float *u_alpha, float *u_beta);
void FOC_SinCos(float theta, float *sine, float *cosine);

#endif
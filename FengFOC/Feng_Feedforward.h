#ifndef __FENG_FEEDFORWARD_H
#define __FENG_FEEDFORWARD_H

/* FengFOC配置文件声明 */
#include "Feng_Config.h"

float Feedforward_CurrentD(float We, float Lq, float Iq);
float Feedforward_CurrentQ(float We, float Ld, float Id, float Flux);
float Feedforward_Velocity(float Speed, float Bandwidth);
float Feedforward_DOB(float Fd, float Pn, float Flux);

#endif // FENG_FEEDFORWARD_H

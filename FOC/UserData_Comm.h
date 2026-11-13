#ifndef __USER_DATA_COMM_H__
#define __USER_DATA_COMM_H__

#include "foc.h"

static inline void User_Usart_Tx(void)
{
    foc.print.fdata[0] = foc.spwm.theta;
    foc.print.fdata[1] = foc.spwm.u_d;
    foc.print.fdata[2] = foc.spwm.u_q;
    foc.print.fdata[3] = foc.spwm.u_alpha;
    foc.print.fdata[4] = foc.spwm.u_beta;
    foc.print.fdata[5] = foc.spwm.u_a;
    foc.print.fdata[6] = foc.spwm.u_b;
    foc.print.fdata[7] = foc.spwm.u_c;
    foc.print.fdata[8] = foc.spwm.duty_a;
    foc.print.fdata[9] = foc.spwm.duty_b;
    foc.print.fdata[10] = foc.spwm.duty_c;
}

#endif
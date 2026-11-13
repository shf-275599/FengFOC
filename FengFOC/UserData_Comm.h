#ifndef __USER_DATA_COMM_H__
#define __USER_DATA_COMM_H__

#include "Feng_foc.h"

static inline void User_Usart_Tx(void)
{
    Feng.print.fdata[0] = Feng.foc.Speed;
    Feng.print.fdata[1] = Feng.foc.Ud;
    Feng.print.fdata[2] = Feng.foc.Uq;
    Feng.print.fdata[3] = Feng.foc.Ualpha;
    Feng.print.fdata[4] = Feng.foc.Ubeta;
    Feng.print.fdata[5] = Feng.foc.Du;
    Feng.print.fdata[6] = Feng.foc.Dv;
    Feng.print.fdata[7] = Feng.foc.Dw;
}

#endif
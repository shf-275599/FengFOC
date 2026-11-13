#ifndef __USER_DATA_COMM_H__
#define __USER_DATA_COMM_H__

#include "Feng_foc.h"

static inline void User_Usart_Tx(void)
{
    foc_sys.print.fdata[0] = foc_sys.foc.Speed;
    foc_sys.print.fdata[1] = foc_sys.foc.Ud;
    foc_sys.print.fdata[2] = foc_sys.foc.Uq;
    foc_sys.print.fdata[3] = foc_sys.foc.Ualpha;
    foc_sys.print.fdata[4] = foc_sys.foc.Ubeta;
    foc_sys.print.fdata[5] = foc_sys.foc.Du;
    foc_sys.print.fdata[6] = foc_sys.foc.Dv;
    foc_sys.print.fdata[7] = foc_sys.foc.Dw;
}

#endif
/*
This file is part of CanFestival, a library implementing CanOpen Stack.

Copyright (C): Edouard TISSERANT and Francis DUPIN
AT91 Port: Peter CHRISTEN

See COPYING file for copyrights details.

This library is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation; either
version 2.1 of the License, or (at your option) any later version.

This library is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public
License along with this library; if not, write to the Free Software
Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

#ifndef __CAN_DRIVER__
#define __CAN_DRIVER__

#include "config.h"
#include "applicfg.h"
#include "can.h"
#include <stdint.h>



/* Message、Message_Initializer、canSend_t 由官方 can.h 定义，此处不再重复定义 */
extern uint16_t    Canopen_ReceiveFlag;
extern uint8_t     Canopen_NodeId;

/************************* To be called by user app ***************************/
unsigned char canSend(CAN_PORT notused, Message *m);
void CANOpen_CAN_CallBack(void);
#endif

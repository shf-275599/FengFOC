#ifndef __FENG_SHELL_H__
#define __FENG_SHELL_H__

#include "Feng_Config.h"

typedef void (*ShellCallback)(float value);

typedef struct
{
    char *Name;
    uint8_t Args;
    ShellCallback Callback;
} SHELL_Typedef_t;

#endif

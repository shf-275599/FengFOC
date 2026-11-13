#ifndef __FOC_PRINT_H__
#define __FOC_PRINT_H__

#include "Feng_config.h"
#include <stdint.h>

/*
 * JustFloat 通道分配（VOFA+ JustFloat 协议，11 通道 + 4 字节帧尾 = 48 字节/帧）：
 */
#define CH_COUNT 11U

typedef struct
{
    float fdata[CH_COUNT]; // 各通道数值
    uint8_t tail[4];       // 帧尾 {0x00,0x00,0x80,0x7f}（+NaN 位模式）
} Feng_PRINT_Typedef_t;

void FOC_Print_Init(Feng_PRINT_Typedef_t *print);
void FOC_Print_Loop(Feng_PRINT_Typedef_t *print);

#endif

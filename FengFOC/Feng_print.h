#ifndef __FENGFOC_PRINT_H__
#define __FENGFOC_PRINT_H__

#include "Feng_config.h"
#include <stdint.h>

/*
 * JustFloat 通道分配（VOFA+ JustFloat 协议，n 通道 + 4 字节帧尾 = 48 字节/帧）：
 */
#define CH_COUNT FENGFOC_PRINT_CH_COUNT

typedef struct
{
    float fdata[CH_COUNT]; // 各通道数值
    uint8_t tail[4];       // 帧尾 {0x00,0x00,0x80,0x7f}（+NaN 位模式）
} FengFOC_PRINT_Typedef_t;

void FengFOC_Print_Init(FengFOC_PRINT_Typedef_t *print);
void FengFOC_Print_Loop(FengFOC_PRINT_Typedef_t *print);

#endif

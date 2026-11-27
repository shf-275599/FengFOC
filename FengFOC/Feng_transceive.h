#ifndef __FENGFOC_TRANSCEIVE_H__
#define __FENGFOC_TRANSCEIVE_H__

#include "Feng_config.h"
#include <stdint.h>

typedef struct
{
    float fdata[CONFIG_TX_CH_COUNT]; // 各通道数值
    uint8_t tail[4];                 // 帧尾 {0x00,0x00,0x80,0x7f}（+NaN 位模式）
} TRANSMIT_Typedef_t;

void Transmit_Init(TRANSMIT_Typedef_t *tx);
void Transmit_Loop(TRANSMIT_Typedef_t *tx);

#endif

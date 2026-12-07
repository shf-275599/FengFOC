#ifndef __FENGFOC_TRANSCEIVE_H__
#define __FENGFOC_TRANSCEIVE_H__

#include "Feng_Config.h"

typedef struct
{
    float fdata[CONFIG_TX_CH_COUNT]; // 各通道数值
    uint8_t tail[4];                 // 帧尾 {0x00,0x00,0x80,0x7f}（+NaN 位模式）
} TRANSMIT_Typedef_t;

typedef struct
{
    uint8_t buffer[CONFIG_RX_BUF_SIZE];
    uint16_t size;
} RECEIVE_Typedef_t;

typedef struct
{
    TRANSMIT_Typedef_t tx;
    RECEIVE_Typedef_t rx;
} TRANSCEIVE_Typedef_t;

void Transmit_Init(TRANSMIT_Typedef_t *tx);
void Transmit_Task(TRANSMIT_Typedef_t *tx);
void Receive_Init(RECEIVE_Typedef_t *rx);
void Receive_Event(RECEIVE_Typedef_t *rx);
void Receive_Task(RECEIVE_Typedef_t *rx);

#endif

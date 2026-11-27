#include "Feng_Transceive.h"
#include "UserData_Communicate.h"
#include "UserData_Function.h"

void Transmit_Init(TRANSMIT_Typedef_t *tx)
{
#if CONFIG_USART_TX_JUSTFLOAT
    /* JustFloat 帧尾 {0x00,0x00,0x80,0x7f}：+NaN 的 IEEE754 位模式，VOFA+ 靠它识别帧边界 */
    tx->tail[0] = 0x00;
    tx->tail[1] = 0x00;
    tx->tail[2] = 0x80;
    tx->tail[3] = 0x7f;
#endif
}

void Transmit_Loop(TRANSMIT_Typedef_t *tx)
{
    /* 终端模式下串口让给 shell，暂停发送波形帧 */
    if (Shell.mode != SHELL_MODE_STREAM)
    {
        return;
    }

    /* 1ms 节流 */
    static uint32_t last_tick = 0U;
    uint32_t now = HAL_GetTick();
    if (now == last_tick)
    {
        return;
    }
    last_tick = now;

#if CONFIG_USART_TX_JUSTFLOAT
    /* 填充串口数据帧的各通道 */
    User_USART_JustFloat_ChannelData();
#endif
    /* 发送数据 */
    User_Transmit((uint8_t *)tx, sizeof(TRANSMIT_Typedef_t));
}

void Receive_Init(RECEIVE_Typedef_t *rx)
{
#if CONFIG_SHELL
    Shell_Init();
#endif
}

void Receive_Event(RECEIVE_Typedef_t *rx)
{
#if CONFIG_SHELL
    /* 交给 shell 按当前模式处理（波形流只识别 "shell"，终端做行编辑） */
    Shell_PushBytes(rx->buffer, rx->size);
#endif
}

void Receive_Loop(RECEIVE_Typedef_t *rx)
{
#if CONFIG_SHELL
    Shell_Loop();
#endif
}

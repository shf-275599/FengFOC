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

void Receive_Event(RECEIVE_Typedef_t *rx)
{
    /* 交给 shell 按当前模式处理（波形流只识别 "shell"，终端做行编辑） */
    Shell_PushBytes(rx->buffer, rx->size);
}

/**
 * @brief   接收兜底：DMA 接收被 HAL 终止后重新挂上
 * @note    仅在主循环调用。溢出等错误会让 HAL 结束接收并保持静默（只调用空的弱回调），
 *          之后不再有中断重挂；这里靠 RxState 回到 READY 发现并重挂，把永久失灵降为丢几个字节后自愈。
 *          正常收发时 READY 与重挂都发生在同一个中断里，主循环看不到。
 */
void Receive_Loop(void)
{
    if (huart3.RxState != HAL_UART_STATE_READY)
    {
        return;
    }

    /* 与 HAL_UARTEx_RxEventCallback 中的重挂一致；DMA 还在收尾时会返回错误，下一圈自动重试 */
    (void)HAL_UARTEx_ReceiveToIdle_DMA(&huart3, Feng.transceive.rx.buffer, sizeof(Feng.transceive.rx.buffer));
    __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);
}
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

    static uint8_t rx_data[CONFIG_RX_BUF_SIZE];
    /* 转存数据 */
    for (uint16_t i = 0; i < CONFIG_RX_BUF_SIZE; i++)
    {
        rx_data[i] = rx->buffer[i];
    }
    /* 将接收到的数据发送回去 */
    HAL_UART_Transmit_DMA(&huart3, rx_data, sizeof(rx_data));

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

    /* 接收自愈兜底（仅在主循环调用）。
     * 高速连续字节流下 DMA 句柄状态会与硬件撕裂（State 卡 BUSY）：之后所有重挂
     * 都被 HAL_DMA_Start_IT 以 HAL_BUSY 拒绝且错误被 (void) 吞掉，形成"重试-失败"
     * 死循环；同时 ORE 标志挂起会让硬件丢弃所有新字节（实测：只重开 IDLEIE 无效）。
     * 这里靠 RxState 回到 READY 发现接收已停，先复位 DMA 句柄、清残留标志，再重挂。
     * 正常收发时 RxState 为 BUSY_RX，第一行即返回，零开销。
     */
    if (huart3.RxState != HAL_UART_STATE_READY)
    {
        return;
    }

    /* DMA 句柄卡 BUSY 时停通道并置回 READY；已 READY 时无操作 */
    (void)HAL_DMA_Abort(huart3.hdmarx);
    /* 清挂起的 ORE（不清则硬件持续丢新字节）与 IDLE 残留标志 */
    __HAL_UART_CLEAR_FLAG(&huart3, UART_CLEAR_OREF | UART_CLEAR_IDLEF);
    /* 与 HAL_UARTEx_RxEventCallback 中的重挂一致 */
    (void)HAL_UARTEx_ReceiveToIdle_DMA(&huart3, rx->buffer, sizeof(rx->buffer));
}

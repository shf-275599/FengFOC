#include "Feng_transceive.h"
#include "UserData_Communicate.h"
#include "UserData_Function.h"

void Print_Transmit_Init(FengFOC_PRINT_Typedef_t *print)
{
#if CONFIG_USART_TX_JUSTFLOAT
    /* JustFloat 帧尾 {0x00,0x00,0x80,0x7f}：+NaN 的 IEEE754 位模式，VOFA+ 靠它识别帧边界 */
    print->tail[0] = 0x00;
    print->tail[1] = 0x00;
    print->tail[2] = 0x80;
    print->tail[3] = 0x7f;
#endif
}

void Print_Transmit_Loop(FengFOC_PRINT_Typedef_t *print)
{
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
    User_Transmit((uint8_t *)print, sizeof(FengFOC_PRINT_Typedef_t));
}

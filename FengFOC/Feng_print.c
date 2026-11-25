#include "Feng_print.h"
#include "UserData_Communicate.h"
#include "UserData_Function.h"

/**
 * @brief 打印帧初始化，设置 JustFloat 帧尾
 * @param print 打印帧结构体指针
 */
void Print_Tx_Init(FengFOC_PRINT_Typedef_t *print)
{
    /* JustFloat 帧尾 {0x00,0x00,0x80,0x7f}：+NaN 的 IEEE754 位模式，VOFA+ 靠它识别帧边界 */
    print->tail[0] = 0x00;
    print->tail[1] = 0x00;
    print->tail[2] = 0x80;
    print->tail[3] = 0x7f;
}

/**
 * @brief  JustFloat 帧发送，主循环轮询调用
 * @note   每 1ms 发送一帧
 */
void Print_Tx_Loop(FengFOC_PRINT_Typedef_t *print)
{
    /* 1ms 节流：控制 JustFloat 帧率（DMA 发送，忙时 User_CommInterfaceSet 内丢帧） */
    static uint32_t last_tick = 0U;
    uint32_t now = HAL_GetTick();
    if (now == last_tick)
    {
        return;
    }
    last_tick = now;

    /* 采集打印数据，填充帧的各通道 */
    User_USART_JustFloat_Transmit();
    /* 整帧发送：CH_COUNT 通道 float + 4 字节帧尾 */
    User_CommInterfaceSet((uint8_t *)print, sizeof(FengFOC_PRINT_Typedef_t));
}

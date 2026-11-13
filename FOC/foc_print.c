#include "foc_print.h"
#include "usart.h"
#include "foc_spwm.h"

static JustFloat_Frame_t txframe = {
    .tail = {0x00, 0x00, 0x80, 0x7f}, /* VOFA+ JustFloat 帧尾，静态初始化免去 Init */
};

/**
 * @brief  JustFloat 帧发送，主循环轮询调用
 * @note   每 1ms 发送一帧（40 字节 @2Mbps 阻塞约 200us）；
 *         阻塞期间 TIM1 中断照常累加 theta 并置标志位，FOC 计算仅延迟不丢角度
 */
void FOC_JustFloatPrint_Loop(void)
{
    static uint32_t last_tick = 0U;
    uint32_t now = HAL_GetTick();

    if (now == last_tick)
    {
        return;
    }
    last_tick = now;

    txframe.fdata[0] = 0;
    txframe.fdata[1] = 0;
    txframe.fdata[2] = 0;
    txframe.fdata[3] = 0;
    txframe.fdata[4] = 0;
    txframe.fdata[5] = 0;
    txframe.fdata[6] = 0;
    txframe.fdata[7] = 0;
    txframe.fdata[8] = 0;

    HAL_UART_Transmit(&huart3, (uint8_t *)&txframe, sizeof(txframe), 0xFFFFU);
}

#include "Feng_Transceive.h"
#include "UserData_Communicate.h"
#include "UserData_Function.h"

#include <stdlib.h>
#include <string.h>

#if CONFIG_UPPER_ADJUST_PARAM

static volatile uint8_t adjust_pending;              // 1 = 收到调参帧待处理
static uint8_t adjust_frame[CONFIG_RX_BUF_SIZE + 1]; // 帧转存区（尾字节存 '\0'）

/* 主循环：最简单解析——strtof 取值、赋值；PID 命令补一次 PID_Init */
static void Adjust_Param_Task(void)
{
    if (adjust_pending == 0U)
    {
        return;
    }
    adjust_pending = 0U;

    /* 解析 "名字:数据"：冒号前存名字，冒号后 strtof 取数值 */
    char name[16];
    float value;
    char *colon = strchr((char *)adjust_frame, ':');
    if ((colon == NULL) || (colon == (char *)adjust_frame) ||
        ((uint16_t)(colon - (char *)adjust_frame) >= sizeof(name)))
    {
        return; // 无冒号 / 名字为空 / 名字超长：丢弃
    }
    memcpy(name, adjust_frame, (uint16_t)(colon - (char *)adjust_frame));
    name[colon - (char *)adjust_frame] = '\0';

    char *end;
    value = strtof(colon + 1, &end);
    if (end == colon + 1)
    {
        return; // 数值无效：丢弃
    }

    PID_Typedef_t *pid = NULL; // 命中的 PID 结构，非 NULL 时重算离散系数

    switch (name[0])
    {
    case 'C': /* 电流环 */
        if (strcmp(name, "CurDKp") == 0)
        {
            Feng.transfer.Current_D.Kp = value;
            pid = &Feng.transfer.Current_D;
        }
        else if (strcmp(name, "CurDKi") == 0)
        {
            Feng.transfer.Current_D.Ki = value;
            pid = &Feng.transfer.Current_D;
        }
        else if (strcmp(name, "CurDKd") == 0)
        {
            Feng.transfer.Current_D.Kd = value;
            pid = &Feng.transfer.Current_D;
        }
        else if (strcmp(name, "CurQKp") == 0)
        {
            Feng.transfer.Current_Q.Kp = value;
            pid = &Feng.transfer.Current_Q;
        }
        else if (strcmp(name, "CurQKi") == 0)
        {
            Feng.transfer.Current_Q.Ki = value;
            pid = &Feng.transfer.Current_Q;
        }
        else if (strcmp(name, "CurQKd") == 0)
        {
            Feng.transfer.Current_Q.Kd = value;
            pid = &Feng.transfer.Current_Q;
        }
        break;

    case 'V': /* 速度环 */
        if (strcmp(name, "VelKp") == 0)
        {
            Feng.transfer.Velocity.Kp = value;
            pid = &Feng.transfer.Velocity;
        }
        else if (strcmp(name, "VelKi") == 0)
        {
            Feng.transfer.Velocity.Ki = value;
            pid = &Feng.transfer.Velocity;
        }
        else if (strcmp(name, "VelKd") == 0)
        {
            Feng.transfer.Velocity.Kd = value;
            pid = &Feng.transfer.Velocity;
        }
        break;

    case 'P': /* 位置环 + 目标位置 */
        if (strcmp(name, "PosKp") == 0)
        {
            Feng.transfer.Position.Kp = value;
            pid = &Feng.transfer.Position;
        }
        else if (strcmp(name, "PosKi") == 0)
        {
            Feng.transfer.Position.Ki = value;
            pid = &Feng.transfer.Position;
        }
        else if (strcmp(name, "PosKd") == 0)
        {
            Feng.transfer.Position.Kd = value;
            pid = &Feng.transfer.Position;
        }
        else if (strcmp(name, "Position") == 0)
        {
            Feng.foc.Target_MAngle = value;
        }
        break;

    case 'S': /* 目标速度 */
        if (strcmp(name, "Speed") == 0)
        {
            Feng.foc.Target_MSpeed = value;
        }
        break;

    case 'I': /* 目标电流 */
        if (strcmp(name, "Id") == 0)
        {
            Feng.foc.Target_Id = value;
        }
        else if (strcmp(name, "Iq") == 0)
        {
            Feng.foc.Target_Iq = value;
        }
        break;

    case 'U': /* 开环电压 */
        if (strcmp(name, "Ud") == 0)
        {
            Feng.foc.Ud_in = value;
        }
        else if (strcmp(name, "Uq") == 0)
        {
            Feng.foc.Uq_in = value;
        }
        break;

    default:
        break;
    }

    if (pid != NULL)
    {
        PID_Init(pid); // PID 参数变更后重算离散系数
    }
}
#endif /* CONFIG_UPPER_ADJUST_PARAM */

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

void Transmit_Task(TRANSMIT_Typedef_t *tx)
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

#if CONFIG_UPPER_ADJUST_PARAM
    if (Shell.mode == SHELL_MODE_STREAM)
    {
        /* 波形流模式：转存调参帧并置标志（新帧覆盖未消费旧帧），主循环解析 */
        memcpy(adjust_frame, rx->buffer, rx->size);
        adjust_frame[rx->size] = '\0';
        adjust_pending = 1U;
    }
#endif
}

void Receive_Task(RECEIVE_Typedef_t *rx)
{
#if CONFIG_SHELL
    /* 按当前模式消费接收字节：波形流只识别 "shell"，终端做行编辑 */
    Shell_Task();
#endif

#if CONFIG_UPPER_ADJUST_PARAM
    if (Shell.mode == SHELL_MODE_STREAM)
    {
        Adjust_Param_Task();
    }
#endif

    /* 接收自愈兜底（仅在主循环调用） */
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

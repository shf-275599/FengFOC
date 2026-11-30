#include "app_callback.h"
#include "FengFOC.h"
#include "MT6701.h"

#include <stdlib.h>
#include <string.h>

extern DMA_HandleTypeDef hdma_usart3_rx;

extern volatile uint16_t adc1_raw_value[3];

/* ==================== VOFA+ 滑块调参（波形流模式旁路） ==================== */

/* 旁路命令表条目：命令名 + 参数成员指针 + 所属 PID 结构指针 */
typedef struct
{
    const char *name;   // 命令名（与终端 shell 的 PID 命令一致）
    float *param;       // 该命令操作的 PID 参数成员
    PID_Typedef_t *pid; // 参数所属 PID 结构（设置后重算离散系数）
} SLIDER_CMD_Typedef_t;

/* 旁路命令表（4 环 × Kp/Ki/Kd） */
static const SLIDER_CMD_Typedef_t Slider_Cmd_Dict[] = {
    {"CurDKp", &Feng.transfer.Current_D.Kp, &Feng.transfer.Current_D},
    {"CurDKi", &Feng.transfer.Current_D.Ki, &Feng.transfer.Current_D},
    {"CurDKd", &Feng.transfer.Current_D.Kd, &Feng.transfer.Current_D},
    {"CurQKp", &Feng.transfer.Current_Q.Kp, &Feng.transfer.Current_Q},
    {"CurQKi", &Feng.transfer.Current_Q.Ki, &Feng.transfer.Current_Q},
    {"CurQKd", &Feng.transfer.Current_Q.Kd, &Feng.transfer.Current_Q},
    {"VelKp", &Feng.transfer.Velocity.Kp, &Feng.transfer.Velocity},
    {"VelKi", &Feng.transfer.Velocity.Ki, &Feng.transfer.Velocity},
    {"VelKd", &Feng.transfer.Velocity.Kd, &Feng.transfer.Velocity},
    {"PosKp", &Feng.transfer.Position.Kp, &Feng.transfer.Position},
    {"PosKi", &Feng.transfer.Position.Ki, &Feng.transfer.Position},
    {"PosKd", &Feng.transfer.Position.Kd, &Feng.transfer.Position},
};

/**
 * @brief   解析 "命令名 数值" 帧，命中 PID 命令则直接赋值生效
 * @param   frame   本次收到的帧首地址
 * @param   size    本次收到的字节数
 * @return  1 = 命中并已处理（不再进 shell）；0 = 未命中
 * @note    静默执行：不回显不打印；数值解析失败（非数字）时静默丢弃该帧。
 *          设置后重调 PID_Init：Ki/Kd 的离散运算系数需重算才能生效，且
 *          积分/微分历史清零（换参数旧积分作废，库设计的预期行为）。
 */
static uint8_t Slider_Parse(const uint8_t *frame, uint16_t size)
{
    for (uint8_t i = 0U; i < (uint8_t)(sizeof(Slider_Cmd_Dict) / sizeof(Slider_Cmd_Dict[0])); i++)
    {
        const char *name = Slider_Cmd_Dict[i].name;
        uint16_t name_len = (uint16_t)strlen(name);

        /* 帧至少为 "名字 一位数值"，且命令名后跟一个空格才匹配 */
        if ((size < (uint16_t)(name_len + 2U)) || (frame[name_len] != ' ') ||
            (memcmp(frame, name, name_len) != 0))
        {
            continue;
        }

        /* 解析空格后的数值（行尾 \r\n 会自动停止解析），非数字则丢弃该帧 */
        char *end;
        float value = strtof((const char *)&frame[name_len + 1U], &end);
        if (end == (const char *)&frame[name_len + 1U])
        {
            return 1U;
        }

        *Slider_Cmd_Dict[i].param = value;
        PID_Init(Slider_Cmd_Dict[i].pid);
        return 1U;
    }
    return 0U;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1)
    {
        MT6701_TriggerRead();
    }
    else if (htim->Instance == TIM2)
    {
        FengFOC_LowPriority_Loop();
    }
}

void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        adc1_raw_value[0] = ADC1->JDR1; // C 相 (IN1)
        adc1_raw_value[1] = ADC1->JDR2; // B 相 (IN2)
        adc1_raw_value[2] = ADC1->JDR3; // A 相 (IN3)

        // FengFOC电机控制实现函数
        FengFOC_HighPriority_Loop();
    }
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART3)
    {
        /* 波形流模式下，滑块调参命令走旁路：静默执行，不进 shell、不回显 */
        uint8_t bypassed = 0U;
        if (Shell.mode == SHELL_MODE_STREAM)
        {
            bypassed = Slider_Parse(Feng.transceive.rx.buffer, Size);
        }

        if (bypassed == 0U)
        {
            Feng.transceive.rx.size = Size; // 记录本次收到的字节数
            Receive_Event(&Feng.transceive.rx);
        }

        /* 打开串口DMA空闲中断接收 */
        HAL_UARTEx_ReceiveToIdle_DMA(huart, Feng.transceive.rx.buffer, sizeof(Feng.transceive.rx.buffer));
    }
}

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1)
    {
        MT6701_ProcessDMA(); // 拉高CS + 解析数据 + CRC校验 + 更新角度
    }
}
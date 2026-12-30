#ifndef __USERDATA_FUNCTION_H__
#define __USERDATA_FUNCTION_H__

#include "main.h"

#include "FengFOC.h"
#include "MT6701.h"
#include "iwdg.h"

extern TIM_HandleTypeDef htim1, htim2;
extern UART_HandleTypeDef huart3;
extern DMA_HandleTypeDef hdma_usart3_rx;
extern ADC_HandleTypeDef hadc1, hadc2;

extern volatile uint16_t adc1_raw_value[3];
extern volatile uint16_t adc2_raw_value;

/**
 * @brief 设置三相 PWM 的 CCR 计数值
 * @param duty_a A 相计数值，0~PWM_ARR
 * @param duty_b B 相计数值，0~PWM_ARR
 * @param duty_c C 相计数值，0~PWM_ARR
 */
static inline void User_PwmDuty_Set(uint32_t duty_a,
                                    uint32_t duty_b,
                                    uint32_t duty_c)
{
    htim1.Instance->CCR1 = duty_a;
    htim1.Instance->CCR2 = duty_b;
    htim1.Instance->CCR3 = duty_c;
}

/**
 * @brief 通信接口发送数据
 * @param ch 数据缓冲区指针，须在发送完成前保持有效
 * @param size 数据长度，单位字节
 */
static inline void User_Transmit(uint8_t *ch, uint16_t size)
{
    (void)HAL_UART_Transmit_DMA(&huart3, ch, size);
}

static inline void User_Peripheral_Init(void)
{
    /* ====== 板上外设初始化 ====== */

    MT6701_Init(); // 初始化编码器

    /* ====== 片上外设初始化 ====== */

    /* 打开串口DMA空闲中断接收，并关闭串口半传输中断 */
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3, (uint8_t *)&Feng.transceive.rx.buffer, CONFIG_RX_BUF_SIZE);
    __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);

    /* 关闭 ADC2 的 DMA1 中断（不需要进 ADC2 的中断） */
    HAL_NVIC_DisableIRQ(DMA1_Channel3_IRQn);
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);      // ADC1 校准
    HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);      // ADC2 校准
    HAL_ADCEx_InjectedStart_IT(&hadc1);                         // ADC1 注入组启动中断
    HAL_ADC_Start_DMA(&hadc2, (uint32_t *)&adc2_raw_value, 1U); // ADC2 DMA 启动

    HAL_TIM_Base_Start_IT(&htim1); // 启动定时器 1 中断
    HAL_TIM_Base_Start_IT(&htim2); // 启动定时器 2 中断

    /* 调试器 halt 时冻结 IWDG：OpenOCD/GDB 取证停核不会触发看门狗复位 */
    __HAL_DBGMCU_FREEZE_IWDG();
}

static inline void User_Motor_Pwm_Init(void)
{
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1); // 启动 PWM 互补通道 1N
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_2); // 启动 PWM 互补通道 2N
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_3); // 启动 PWM 互补通道 3N
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);    // 启动 PWM 通道 1
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);    // 启动 PWM 通道 2
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);    // 启动 PWM 通道 3

    /* 设计系统开始数值 */
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0);
}

/**
 * @brief 关闭三相 PWM 输出（封波），与 User_Motor_Pwm_Init 对称
 * @note  供电机停止/故障路径调用：高级定时器 MOE 清零后，CCR 保持原值也不会输出到引脚
 */
static inline void User_Motor_Pwm_Stop(void)
{
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_3);
    HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_1);
    HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_2);
    HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_3);
}

static inline float User_Vbus_Data_Get(void)
{
    /* 母线电压实测：PC5 分压 16:1 × 3.3V / 4096，夹 6V 下限防归一化除零/欠压调制比爆炸 */
    return (float)adc2_raw_value * (16.0f * 3.3f / 4096.0f);
}

static inline int32_t User_PhaseCurrent_Data_Get(uint8_t ADC_Channel)
{
    /**
     * @note 由于基尔霍夫电流定律：Ia + Ib + Ic ≡ 0
     *       所以可以只获取两相电流，第三相电流可以通过计算得到
     */
    int32_t adc_value = 0;
    switch (ADC_Channel)
    {
    case 0:
        adc_value = adc1_raw_value[2]; // A 相 (IN3/JDR3, 原理图 IA)
        break;
    case 1:
        adc_value = adc1_raw_value[1]; // B 相 (IN2/JDR2, 原理图 IB)
        break;
    case 2:
        adc_value = adc1_raw_value[0]; // C 相 (IN1/JDR1, 原理图 IC)
        break;
    default:
        break;
    }
    return adc_value;
}

static inline float User_Encoder_radData_Get(void)
{
    float encoder_angle = 0.0f;
    encoder_angle = MT6701_GetAngle();
    return encoder_angle;
}

static inline void User_Delay(uint32_t ms)
{
    /* 分段延时并喂狗：长阻塞期间不触发 IWDG 复位 */
    /* （高环风暴或系统锁死时执行不到本函数，超时自愈机制不受影响） */
    while (ms > 0)
    {
        HAL_IWDG_Refresh(&hiwdg);
        uint32_t step = (ms > 200) ? 200 : ms;
        HAL_Delay(step);
        ms -= step;
    }
}

#endif
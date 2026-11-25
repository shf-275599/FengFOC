#ifndef __USERDATA_FUNCTION_H__
#define __USERDATA_FUNCTION_H__

#include "main.h"

#include "FengFOC.h"
#include "MT6701.h"

extern TIM_HandleTypeDef htim1, htim2;
extern UART_HandleTypeDef huart3;
extern ADC_HandleTypeDef hadc1, hadc2;

extern volatile uint16_t adc1_raw_value[3];
extern volatile uint16_t adc2_raw_value;

static inline void User_Transfer_Parameter_Init(FengFOC_SYSTEM_Typedef_t *user)
{
    /* 电流环参数 */
    user->transfer.Current_D.Kp = 2.0f;
    user->transfer.Current_D.Ki = 18800.0f;
    user->transfer.Current_D.Kd = 0.0f;
    user->transfer.Current_D.Wc = 100.0f;
    user->transfer.Current_D.OutMax = 6.0f; // 12V 母线 SVPWM 线性区 ≈ 6.9V，取 ±6V
    user->transfer.Current_D.OutMin = -6.0f;
    user->transfer.Current_D.IntMax = 8.0f; // 积分限幅略宽于输出限幅
    user->transfer.Current_D.IntMin = -8.0f;

    user->transfer.Current_Q.Kp = 2.0f;
    user->transfer.Current_Q.Ki = 18800.0f;
    user->transfer.Current_Q.Kd = 0.0f;
    user->transfer.Current_Q.Wc = 100.0f;
    user->transfer.Current_Q.OutMax = 6.0f;
    user->transfer.Current_Q.OutMin = -6.0f;
    user->transfer.Current_Q.IntMax = 10.0f; // Q 轴积分更宽：要扛负载和反电动势残余
    user->transfer.Current_Q.IntMin = -10.0f;

    /* 转速环参数 */
    user->transfer.Velocity.Kp = 0.01f;
    user->transfer.Velocity.Ki = 0.5f;
    user->transfer.Velocity.Kd = 0.0f;
    user->transfer.Velocity.Wc = 100.0f;
    user->transfer.Velocity.OutMax = 1.6f;
    user->transfer.Velocity.OutMin = -1.6f;
    user->transfer.Velocity.IntMax = 2.0f;
    user->transfer.Velocity.IntMin = -2.0f;

    /* 位置环参数 */
    user->transfer.Position.Kp = 80.0f;
    user->transfer.Position.Ki = 0.0f;
    user->transfer.Position.Kd = 0.0f;
    user->transfer.Position.Wc = 100.0f;
    user->transfer.Position.OutMax = 10.0f;
    user->transfer.Position.OutMin = -10.0f;
    user->transfer.Position.IntMax = 10.0f;
    user->transfer.Position.IntMin = -10.0f;

    /* 响应倍数参数 */
    user->value.Response = 5; // 响应带宽倍数(核心参数)

    /* 滤波器参数 */
    user->transfer.LPF_D.Wc = 31415.96f;     // 电机D轴电流滤波->截止频率
    user->transfer.LPF_Q.Wc = 31415.96f;     // 电机Q轴电流滤波->截止频率
    user->transfer.LPF_encoder.Wc = 2000.0f; // 速度信号滤波->截止频率

    /* 锁相环参数 */
    user->transfer.PLL_encoder.Kp = 848.528f;  // 锁相环->比例项增益
    user->transfer.PLL_encoder.Ki = 360000.0f; // 锁相环->积分项增益

    /* 最速控制参数 */
#if IS_LTD_MODE
    user->transfer.LTD.r = 0.3f; // LTD最速控制->跟踪因子2rad/s合适
#endif

#if CONFIG_VELOCITY_FF
    user->value.VelFF_Beta = 62.8f; // (float)转速环角频率(前馈补偿参数)
#endif

    /* 电机本体参数 */
    user->motor.identify.Rs = 5.9842254066f;   // 相线电阻，Ω
    user->motor.identify.Ld = 0.00075569f;     // D 轴电感，H
    user->motor.identify.Lq = 0.00088331f;     // Q 轴电感，H
    user->motor.identify.Flux = 0.0080110757f; // 磁链，Wb
}

static inline void User_Motor_Parameter_Init(FengFOC_SYSTEM_Typedef_t *user)
{
    user->foc.Target_MSpeed = 0.0f;
    user->foc.Target_MAngle = 20.0f;
    user->foc.Target_Id = 0.0f;
    user->foc.Target_Iq = 0.0f;
    user->foc.Target_Vf_Uq = 0.0f;
    user->foc.Target_IF_Iq = 0.0f;
    user->foc.Speed_in = 0.0f;
    user->foc.Ud_in = 0.0f;
    user->foc.Uq_in = 0.0f;
    user->foc.Ualpha = 0.0f;
    user->foc.Ubeta = 0.0f;
    user->foc.Da = 0.0f;
    user->foc.Db = 0.0f;
    user->foc.Dc = 0.0f;
    user->foc.sine = 0.0f;
    user->foc.cosine = 0.0f;
    user->foc.Real_Vbus = 0.0f; // 母线电压标称初值：强拖标定早于首次实测更新，防归一化除零；之后被 1ms 实测覆盖
    user->foc.Real_Temp = 0.0f;

    /* motor 电机与硬件量化参数 */
    user->motor.Poles = 7;       // 极对数，2208/4006 云台电机
    user->motor.VBUS = 12.0f;    // 母线电压，与供电一致
    user->motor.Motor_Dir = 1;   // 电机方向，1 正向 -1 反向
    user->motor.Encoder_Dir = 1; // 编码器方向，接编码器后校准

    /**
     * @brief 保证算出的占空比与高侧 MOS 管实际导通时间方向一致
     *        抵消硬件链路上的反相，保证控制量的正负号不因硬件反相而改变方向
     * PWM1 高有效 +1
     * PWM2 低有效 +1
     * PWM1 低有效 −1
     * PWM2 高有效 −1
     * @example 1.高电平有效下
     *            PWM1 模式：CNT < CCR 时输出高电平 → 高电平宽度 ∝ CCR；
     *            PWM2 模式：CNT > CCR 时输出高电平 → 高电平宽度 = 周期 − CCR
     *            同样写 CCR = 0.7 × ARR，PWM2 输出的高电平只有 30%
     * @example 2.配成 LOW 有效会把整条波形上下翻转
     * @example 3.有些驱动芯片输入低有效，或板级设计加了反相
     * 总规则：整条链路反相次数为偶数 → PWM_Dir = +1，奇数 → -1
     */
    uint8_t is_pwm2 = ((htim1.Instance->CCMR1 & TIM_CCMR1_OC1M) == TIM_OCMODE_PWM2);
    uint8_t is_low = ((htim1.Instance->CCER & TIM_CCER_CC1P) != 0U);
    user->motor.PWM_Dir = (is_pwm2 != is_low) ? -1 : 1; // PWM1+高有效+驱动同相 = 偶次反相 → +1；反之 -1
    user->motor.PWM_ARR = htim1.Instance->ARR;          // (uint32_t)满占空比 = CubeMX TIM1 Period，改 .ioc 需同步

    user->motor.Current_Dir0 = -1;    // 相电流采样方向，接电流环后校准
    user->motor.Current_Dir1 = -1;    // 相电流采样方向，接电流环后校准
    user->motor.Current_Num = 0;      // 采样通道，0->AB 相 1->AC 相 2->BC 相
    user->motor.ADC_Precision = 4096; // 12 位 ADC 满量程
    user->motor.Amplifier = 50.0f;    // 电流采样运放增益
    user->motor.MCU_Voltage = 3.3f;   // MCU 电压基准
    user->motor.Sampling_Rs = 0.005f; // 采样电阻
}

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
 * @brief 通信接口发送数据（DMA 非阻塞）
 * @param ch 数据缓冲区指针，须在发送完成前保持有效（Feng.print 为全局量，满足）
 * @param size 数据长度，单位字节
 * @note   上一帧未发完时返回 HAL_BUSY，本帧丢弃；TX DMA 为 Normal 模式发完自动停，
 *         1ms 节流 > 单帧发送时长（CH_COUNT×4+4 字节 @2Mbps），正常时序不会触发丢帧
 */
static inline void User_CommInterfaceSet(uint8_t *ch, uint16_t size)
{
    (void)HAL_UART_Transmit_DMA(&huart3, ch, size);
}

static inline void User_Peripheral_Init(void)
{
    /* ====== 板上外设初始化 ====== */

    MT6701_Init(); // 初始化编码器

    /* ====== 片上外设初始化 ====== */

    /* 关闭 ADC2 的 DMA1 中断（不需要进 ADC2 的中断） */
    HAL_NVIC_DisableIRQ(DMA1_Channel3_IRQn);

    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED); // ADC1 校准
    HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED); // ADC2 校准

    HAL_ADCEx_InjectedStart_IT(&hadc1);                         // ADC1 注入组启动中断
    HAL_ADC_Start_DMA(&hadc2, (uint32_t *)&adc2_raw_value, 1U); // ADC2 DMA 启动

    HAL_TIM_Base_Start_IT(&htim1); // 启动定时器 1 中断
    HAL_TIM_Base_Start_IT(&htim2); // 启动定时器 2 中断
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
    HAL_Delay(ms);
}

#endif
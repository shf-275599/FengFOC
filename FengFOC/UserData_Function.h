#ifndef __USERDATA_FUNCTION_H__
#define __USERDATA_FUNCTION_H__

#include "UserData_Config.h"

#include "FengFOC.h"
#include "main.h"
#include "tim.h"
#include "usart.h"

/**
 * @brief 电机上电初始化，填写结构体控制参数与电机硬件参数
 * @param user 系统结构体指针
 */
static inline void User_Motor_Init(FengFOC_SYSTEM_Typedef_t *user)
{
    user->foc.Target_MSpeed = 0.0f;
    user->foc.Target_MAngle = 0.0f;
    user->foc.Target_Id = 0.0f;
    user->foc.Target_Iq = 0.0f;
    user->foc.Target_Vf_Uq = 0.0f;
    user->foc.Target_IF_Iq = 0.0f;
    user->foc.Speed_in = 0.0f;
    user->foc.Ud_in = 0.0f;
    user->foc.Uq_in = 0.0f;
    user->foc.Ualpha = 0.0f;
    user->foc.Ubeta = 0.0f;
    user->foc.Du = 0.0f;
    user->foc.Dv = 0.0f;
    user->foc.Dw = 0.0f;
    user->foc.sine = 0.0f;
    user->foc.cosine = 0.0f;
    user->foc.Real_Vbus = 0.0f;
    user->foc.Real_Temp = 0.0f;

    /* motor 电机与硬件量化参数 */
    user->motor.Poles = 7;       // (uint8_t)极对数，2208/4006 云台电机
    user->motor.VBUS = 12.0f;    // (float)母线电压，与供电一致
    user->motor.Motor_Dir = 1;   // (int8_t)电机方向，1 正向 -1 反向
    user->motor.Encoder_Dir = 1; // (int8_t)编码器方向，接编码器后校准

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

    user->motor.Current_Dir0 = -1;    // (int8_t)相电流采样方向，接电流环后校准
    user->motor.Current_Dir1 = -1;    // (int8_t)相电流采样方向，接电流环后校准
    user->motor.Current_Num = 0;      // (uint8_t)采样通道，0->AB 相 1->AC 相 2->BC 相
    user->motor.ADC_Precision = 4096; // (uint32_t)12 位 ADC 满量程
    user->motor.Amplifier = 50.0f;    // (float)电流采样运放增益
    user->motor.MCU_Voltage = 3.3f;   // (float)ADC 电压基准
    user->motor.Sampling_Rs = 0.020f; // (float)采样电阻，V1.0 旧板 20mΩ（参考工程：V1.3 及以下 20mΩ）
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
 * @brief 通信接口发送数据
 * @param ch 数据缓冲区指针
 * @param size 数据长度，单位字节
 */
static inline void User_CommInterfaceSet(uint8_t *ch, uint16_t size)
{
    HAL_UART_Transmit(&huart3, ch, size, 0xFFFFU);
}

#endif
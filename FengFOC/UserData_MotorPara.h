#ifndef __USERDATA_MOTORPARA_H__
#define __USERDATA_MOTORPARA_H__

#include "FengFOC.h"

extern TIM_HandleTypeDef htim1, htim2;

static inline void User_Motor_Parameter_Init(FengFOC_SYSTEM_Typedef_t *user)
{
    // +---------------------------------------------------------+
    // |                  电机实体参数 Motor 填写                 |
    // +---------------------------------------------------------+
    user->foc.Target_MSpeed = 5.0f;
    user->foc.Target_MAngle = 0.0f;
    user->foc.Target_Id = 0.0f;
    user->foc.Target_Iq = 0.0f;

    user->foc.Target_VF_Uq = 1.0f;
#if CONFIG_MOTOR == 0x00 // 2208 电机
    user->foc.Target_IF_Iq = 0.42f;
#elif CONFIG_MOTOR == 0x01 // 4006 电机
    user->foc.Target_IF_Iq = 0.88f;
#endif

    user->foc.Ud_in = 0.0f;
    user->foc.Uq_in = 0.0f;

/* 电机电气参数 */
#if CONFIG_MOTOR == 0x00                    // 2208 电机
    user->motor.identify.Rs = 5.74336f;     // 相线电阻
    user->motor.identify.Ld = 0.000095198f; // D轴电感
    user->motor.identify.Lq = 0.000095198f; // Q轴电感
    user->motor.identify.Flux = 0.00480f;   // 电机磁链
#elif CONFIG_MOTOR == 0x01                  // 4006 电机
    user->motor.identify.Rs = 0.192275f;   // 相线电阻
    user->motor.identify.Ld = 3.20915e-6f; // D轴电感
    user->motor.identify.Lq = 3.20915e-6f; // Q轴电感
    user->motor.identify.Flux = 0.002536f; // 电机磁链
#endif

    /* 电机与硬件量化参数 */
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

#endif
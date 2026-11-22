#ifndef __FENGFOC_CONFIG_H__
#define __FENGFOC_CONFIG_H__

#include "Feng_math.h"
#include "UserData_Config.h"

#define CONFIG_MOTOR_RUN_MODE Switch_Motor_Run_Mode // 选择电机运行模式

#define CONFIG_PWM_MOD Switch_Motor_PWM_MOD // 选择 PWM 调制方式

#define CONFIG_SPWM_INJECT_MOD Switch_SPWM_INJECT_MOD // 选择 SPWM 注入调制方式

#define CONFIG_PRINTF_DEBUG Enable_Printf_Debug // 选择是否开启打印调试

#define CONFIG_TX_CH_COUNT Define_TX_CH_COUNT // 设置发送通道数量

#define PMSM_RUN_T TIM_T

#endif
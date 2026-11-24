#ifndef __FENGFOC_CONFIG_H__
#define __FENGFOC_CONFIG_H__

#include "Feng_math.h"
#include "UserData_Config.h"

#define CONFIG_MOTOR_MODE Switch_Motor_Mode // 选择电机运行模式

#define CONFIG_PWM_MODE Switch_Motor_PWM_Mode // 选择 PWM 调制方式

#define CONFIG_SPWM_INJECT_MODE Switch_SPWM_Inject_Mode // 选择 SPWM 注入方式

#define CONFIG_Velocity_CONTROL_MODE Switch_Velocity_Control_Mode // 选择转速环控制模式

#define CONFIG_IDENTIFY_MODE Switch_Motor_Identify_Mode // 选择电机参数辨识模式

#define CONFIG_CURRENT_FF Enable_Current_Feedforward // 选择是否开启电流前馈

#define CONFIG_VELOCITY_FF Enable_Velocity_Feedforward // 选择是否开启转速前馈

#define CONFIG_PRINTF_DEBUG Enable_Printf_Debug // 选择是否开启打印调试

#define CONFIG_TX_CH_COUNT Define_TX_Channel_Count // 设置发送通道数量

// ======================== 控制系统离散周期 宏定义 =========================
// 离散控制周期大小
#define PMSM_RUN_T TIM_T // 系统离散运行时间

#endif
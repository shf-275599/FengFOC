#ifndef __FENGFOC_CONFIG_H__
#define __FENGFOC_CONFIG_H__

#include "Feng_Math.h"
#include "UserData_Config.h"

#define CONFIG_MOTOR Switch_Motor // 选择使用的电机

#define CONFIG_MOTOR_MODE Switch_Motor_Mode // 选择电机运行模式

#define CONFIG_PWM_MODE Switch_Motor_PWM_Mode // 选择 PWM 调制方式

#define CONFIG_SPWM_INJECT_MODE Switch_SPWM_Inject_Mode // 选择 SPWM 注入方式

#define CONFIG_VELOCITY_CONTROL_MODE Switch_Velocity_Control_Mode // 选择转速环控制模式

#define CONFIG_FILTER_MODE Switch_Filter_Mode // 选择滤波器模式

#define CONFIG_IDENTIFY_MODE Switch_Motor_Identify_Mode // 选择电机参数辨识模式

#define CONFIG_CURRENT_FF Enable_Current_Feedforward // 使能电流前馈

#define CONFIG_VELOCITY_FF Enable_Velocity_Feedforward // 使能转速前馈

#define CONFIG_USART_TX_JUSTFLOAT Enable_USART_TX_JustFloat // 使能串口 JustFloat 帧发送

#define CONFIG_TX_CH_COUNT Define_TX_Channel_Count // 设置发送通道数量

#define CONFIG_RX_BUF_SIZE Define_RX_Buffer_Size // 接收缓冲区大小

#define CONFIG_UPPER_ADJUST_PARAM Enable_Upper_Adjust_PARAM // 使能上位机调整参数

/* ======================== 死区配置 宏定义 ========================= */
/* 使能死区 */
#define CONFIG_ENABLE_DEADZONE Enable_DeadZone
/* 死区时间 */
#define CONFIG_DEADZONE_T Define_DeadZone_Td
/* 死区零点附近斜坡角度 */
#define CONFIG_DEADZONE_THETA_T Define_DeadZone_Theta_T

/* ======================== 控制系统离散周期 宏定义 ========================= */
/* 离散控制周期大小 */
#define PMSM_RUN_T TIM_T

#endif
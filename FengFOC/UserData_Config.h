#ifndef __USERDATA_CONFIG_H__
#define __USERDATA_CONFIG_H__

/**
 * @description: 宏定义决定“电机运行模式”
 * @reminder: 0->MOTOR_MODE_VF_OPENLOOP  VF压频比开环        (开环强拖)
 * @reminder: 1->MOTOR_MODE_IF_OPENLOOP  IF流频比开环        (开环强拖)
 * @reminder: 2->MODE_Voltag_OPEN        电压开环            (高精度编码器提供Rad)
 * @reminder: 3->MODE_Current_SINGLE     电流单闭环          (高精度编码器提供Rad)
 * @reminder: 4->MODE_VelCur_DOUBLE      速度-电流串级闭环    (高精度编码器提供Rad)
 * @reminder: 5->MODE_PosVelCur_THREE    位置-速度-电流三环   (高精度编码器提供Rad)
 * @reminder: 与 FengFOC.h 中 MOTOR_RUN_MODE_* 的 0x01/0x02 编码一致，填其他值不匹配任何分支（电机无输出）
 * @return {*}
 */
#define Switch_Motor_Mode 3U

/**
 * @description: 宏定义 0-1 决定“电机矢量控制底层算法”(默认 SPWM)
 * @reminder: 0->使用带“三次谐波注入”优化后的 SPWM 脉宽调制技术
 * @reminder: 1->使用七段式的 SVPWM 空间矢量合成的电机控制技术
 * @return {*}
 */
#define Switch_Motor_PWM_Mode 1U

/**
 * @description: 宏定义 0-1 决定“SPWM 的零序注入模式”
 * @reminder: 0->不进行零序注入
 * @reminder: 1->min-max 零序注入
 * @reminder: 2->三次谐波注入
 * @return {*}
 */
#define Switch_SPWM_Inject_Mode 2U

/**
 * @description: 宏定义决定“打印调试”是否开启
 * @reminder: 0->不开启打印调试
 * @reminder: 1->开启打印调试
 * @return {*}
 */
#define Enable_Printf_Debug 1U

/**
 * @description: 宏定义决定“打印通道数”
 * @reminder: N->打印通道数为 N 个
 * @return {*}
 */
#define Define_TX_Channel_Count 21U

/**
 * @description: 宏定义决定“定时器中断频率周期”
 * @reminder: TIM_T->定时器中断周期，单位 s（最大频率的控制周期）
 * @return {*}
 */
#define TIM_T 5e-5

#endif

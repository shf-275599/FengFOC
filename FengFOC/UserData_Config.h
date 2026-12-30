#ifndef __USERDATA_CONFIG_H__
#define __USERDATA_CONFIG_H__


/**
 * @description: 宏定义 0-1 决定“使用的电机”(默认使用 2208 电机)
 * @reminder: 0->2208电机   （适合小功率代码验证）
 * @reminder: 1->4006电机   （适合跑无感算法，仅大电机可跑无感）
 * @return {*}
 */
#define Switch_Motor 1

/**
 * @description: 宏定义决定“电机运行模式”
 * @reminder: 0->MOTOR_MODE_VF_OPENLOOP  VF压频比开环        (开环强拖)
 * @reminder: 1->MOTOR_MODE_IF_OPENLOOP  IF流频比开环        (开环强拖)
 * @reminder: 2->MODE_Voltag_OPEN        电压开环            (高精度编码器提供 Rad)
 * @reminder: 3->MODE_Current_SINGLE     电流单闭环          (高精度编码器提供 Rad)
 * @reminder: 4->MODE_VelCur_DOUBLE      速度-电流串级闭环    (高精度编码器提供 Rad)
 * @reminder: 5->MODE_PosVelCur_THREE    位置-速度-电流三环   (高精度编码器提供 Rad)
 * @reminder: 与 FengFOC.h 中 MOTOR_RUN_MODE_* 的 0x01/0x02 编码一致，填其他值不匹配任何分支（电机无输出）
 * @return {*}
 */
#define Switch_Motor_Mode 0

/**
 * @description: 宏定义 0-1 决定“电机矢量控制底层算法”(默认 SPWM)
 * @reminder: 0->使用带“三次谐波注入”优化后的 SPWM 脉宽调制技术
 * @reminder: 1->使用七段式的 SVPWM 空间矢量合成的电机控制技术
 * @return {*}
 */
#define Switch_Motor_PWM_Mode 1

/**
 * @description: 宏定义 0-1 决定“SPWM 的零序注入模式”
 * @reminder: 0->不进行零序注入
 * @reminder: 1->min-max 零序注入
 * @reminder: 2->三次谐波注入
 * @return {*}
 */
#define Switch_SPWM_Inject_Mode 2

/**
 * @description: 宏定义 0-3 决定“电机速度环”的控制方式(默认使用PI控制)
 * @reminder: 0->Control_PID    电流环“PI控制”，转速环“PI 控制”
 * @reminder: 1->Control_LADRC  电流环“PI控制”，转速环“Ladrc 线性自抗扰控制”
 * @reminder: 2->Control_SMC    电流环“PI控制”，转速环“SMC 传统滑模控制”
 * @reminder: 3->Control_STA    电流环“PI控制”，转速环“STA 超螺旋滑模控制”
 * @reminder: （当前仅实现 0：PID，配置 1~3 运行时回落 0）
 * @return {*}
 */
#define Switch_Velocity_Control_Mode 0

/**
 * @description: 宏定义 0-2 决定“滤波算法使用上的选择”(默认使用二阶巴特沃斯滤波器)
 * @reminder: 0->Filter_ButterWorth     二阶巴特沃斯滤波器
 * @reminder: 1->Fitler_ChebyShev       切比雪夫二阶I型
 * @reminder: 2->Fitler_Bessel          二阶贝塞尔滤波器
 * @return {*}
 */
#define Switch_Filter_Mode 0

/**
 * @description: 宏定义 0-2 决定“电机参数辨识”额外数据的测量(默认关闭，首次上电需要 1)
 * @reminder: 0->不开启电机的参数辨识
 * @reminder: 1->开启辨识，只执行基础的 Rs、Ls（适用于 SPMSM 表贴电机，实际测 Ld）
 * @reminder: 2->开启辨识，只执行基础的 Rs、Ld、Lq（适用于 IPMSM 内置式电机，需要电机与定位 0 度后，锁定电机测电感）
 * @reminder: 3->开启辨识，单独的 Flux。J 和 B 暂时还无法实现...
 * @reminder: 所有任务之前，可提前填入粗略的参数，让电机勉强运行起来
 * @reminder: 之所以单独测，是因为 Flux 想要电机空载旋转，而和锁定电机测电感相悖
 * @reminder: 选择 3 号宏定义，需调好角度闭环回路才可开启...会占用电机运行时间
 * @return {*}
 */
#define Switch_Motor_Identify_Mode 0

/**
 * @description: 宏定义决定“电流前馈”是否开启
 * @reminder: 0->不开启电流前馈
 * @reminder: 1->开启电流前馈
 * @return {*}
 */
#define Enable_Current_Feedforward 1

/**
 * @description: 宏定义决定“转速前馈”是否开启
 * @reminder: 0->不开启转速前馈
 * @reminder: 1->开启转速前馈
 * @return {*}
 */
#define Enable_Velocity_Feedforward 0

/**
 * @description: 宏定义决定“串口发送 JustFloat 帧”是否开启
 * @reminder: 0->不开启 JustFloat 帧
 * @reminder: 1->开启 JustFloat 帧
 * @return {*}
 */
#define Enable_USART_TX_JustFloat 1

/**
 * @description: 宏定义决定“打印通道数”
 * @reminder: N->打印通道数为 N 个
 * @return {*}
 */
#define Define_TX_Channel_Count 54

/**
 * @description: 宏定义决定“串口接收缓冲区大小”
 * @reminder: N->接收缓冲区大小为 N 字节
 * @return {*}
 */
#define Define_RX_Buffer_Size 128

/**
 * @description: 宏定义决定“使能上位机调整参数”是否开启
 * @reminder: 0->不开启上位机调整参数
 * @reminder: 1->开启上位机调整参数
 * @return {*}
 */
#define Enable_Upper_Adjust_PARAM 1

/**
 * @description: 宏定义决定“使能死区”是否开启
 * @reminder: 0->不开启死区
 * @reminder: 1->开启死区
 * @return {*}
 */
#define Enable_DeadZone 1

/**
 * @description: 宏定义决定“死区时间”
 * @reminder: DeadZone_T->死区时间，单位 s
 * @return {*}
 */
#define Define_DeadZone_Td 0.5e-6f

/**
 * @description: 宏定义决定“死区零点附近斜坡角度”
 * @reminder: DeadZone_Theta_T->死区零点附近斜坡角度，单位 rad
 * @return {*}
 */
#define Define_DeadZone_Theta_T 0.2f

/**
 * @description: 宏定义决定“定时器中断频率周期”
 * @reminder: TIM_T->定时器中断周期，单位 s（最大频率的控制周期）
 * @return {*}
 */
#define TIM_T 5e-5

#endif

#include "FengFOC.h"

#include "UserData_Config.h"
#include "UserData_Function.h"
#include "UserData_TransferPara.h"
#include "UserData_MotorPara.h"

static void Function_Motor_Start(void);
static void Function_Motor_Stop(void);
static void Function_Set_Ud_In(float Ud_in);
static void Function_Set_Uq_In(float Uq_in);
static void Function_Set_Target_Id(float Target_Id);
static void Function_Set_Target_Iq(float Target_Iq);
static void Function_Set_Target_MSpeed(float Target_MSpeed);
static void Function_Set_Target_MAngle(float Target_MAngle);
static void Function_Set_TxData(uint8_t Channel, float Data);

FengFOC_SYSTEM_Typedef_t Feng = {
    .Func_MotorStart = Function_Motor_Start,
    .Func_MotorStop = Function_Motor_Stop,
    .Func_Set_Ud_In = Function_Set_Ud_In,
    .Func_Set_Uq_In = Function_Set_Uq_In,
    .Func_Set_Target_Id = Function_Set_Target_Id,
    .Func_Set_Target_Iq = Function_Set_Target_Iq,
    .Func_Set_Target_MSpeed = Function_Set_Target_MSpeed,
    .Func_Set_Target_MAngle = Function_Set_Target_MAngle,
    .Func_Set_TxData = Function_Set_TxData,
}; // 系统全局结构体

volatile uint16_t adc1_raw_value[3];
volatile uint16_t adc2_raw_value;

// ============================= FengFOC版本代码(仅声明) ============================
static void Transfer_PID_Task(void *pid, float target, float feedback);
static void Transfer_LTD_Task(LTD_Typedef_t *ltd, float *output, float input);
static void Transfer_LPF_Task(LPF_Typedef_t *lpf, float input);
static void Transfer_PLL_Task(PLL_Typedef_t *pll, uint8_t mode, uint8_t Poles, float input_Rad);
static void Transfer_Init(FengFOC_SYSTEM_Typedef_t *feng);
static void Transfer_Null(FengFOC_SYSTEM_Typedef_t *feng);
static void Current_Offset_Init(FengFOC_SYSTEM_Typedef_t *feng);
static void Encoder_Offset_Init(FengFOC_SYSTEM_Typedef_t *feng);
static void Current_Read(FengFOC_SYSTEM_Typedef_t *feng);
static void Current_Calculate(FengFOC_SYSTEM_Typedef_t *feng);
static float Encoder_Read(void);
static void (*const Control_Function[])(void *, float, float) = {
    Transfer_PID_Task, // PID
    // Transfer_Ladrc_Task, // Ladrc-线性自抗扰控制
    // Transfer_SMC_Task,   // SMC-传统滑模控制
    // Transfer_STA_Task    // STA-超螺旋算法
};
static void Encoder_Virtual_Angle(FengFOC_SYSTEM_Typedef_t *feng);
static void Encoder_Sensor_Angle(FengFOC_SYSTEM_Typedef_t *feng);
static void (*const Encoder_Calculate[])(FengFOC_SYSTEM_Typedef_t *feng) = {
    Encoder_Virtual_Angle, // MOTOR_MODE_VF_OPENLOOP = 0
    Encoder_Virtual_Angle, // MOTOR_MODE_IF_OPENLOOP = 1
    Encoder_Sensor_Angle,  // MOTOR_MODE_Voltag_OPEN = 2
    Encoder_Sensor_Angle,  // MOTOR_MODE_Current_SINGLE = 3
    Encoder_Sensor_Angle,  // MOTOR_MODE_VelCur_DOUBLE = 4
    Encoder_Sensor_Angle   // MOTOR_MODE_PosVelCur_THREE = 5
};
static void Control_Current_SINGLE(FengFOC_SYSTEM_Typedef_t *feng);
static void Control_VelCur_DOUBLE(FengFOC_SYSTEM_Typedef_t *feng);
static void Control_PosVelCur_THREE(FengFOC_SYSTEM_Typedef_t *feng);
static void (*const Control_Calculate[])(FengFOC_SYSTEM_Typedef_t *feng) = {
    Transfer_Null,          // MOTOR_MODE_VF_OPENLOOP    = 0
    Control_Current_SINGLE, // MOTOR_MODE_IF_OPENLOOP    = 1
    Transfer_Null,          // MOTOR_MODE_Voltag_OPEN    = 2
    Control_Current_SINGLE, // MOTOR_MODE_Current_SINGLE = 3
    Control_VelCur_DOUBLE,  // MOTOR_MODE_VelCur_DOUBLE  = 4
    Control_PosVelCur_THREE // MOTOR_MODE_PosVelCur_THREE = 5
};
void Identify_Rs_Offline_Task(FengFOC_SYSTEM_Typedef_t *feng);
void Identify_Ls_Offline_Task(FengFOC_SYSTEM_Typedef_t *feng);
void Identify_Flux_Offline_Task(FengFOC_SYSTEM_Typedef_t *feng);
void PwmDuty_Set(uint32_t Da, uint32_t Db, uint32_t Dc);
static void Pwm_Driver(FengFOC_SYSTEM_Typedef_t *feng, float u_alpha, float u_beta);
static void Vbus_and_Temp_Data_Get(FengFOC_SYSTEM_Typedef_t *feng);
static void Status_Switch(FengFOC_SYSTEM_Typedef_t *feng);
static void ErrStatus_Handle(FengFOC_SYSTEM_Typedef_t *feng);
static void Status_Reset(FengFOC_SYSTEM_Typedef_t *feng);
static void Transmit_Normal_Task(FengFOC_SYSTEM_Typedef_t *feng);
static void FengFOC_InitManage_Task(FengFOC_SYSTEM_Typedef_t *feng);
static void FengFOC_StatusManage_Task(FengFOC_SYSTEM_Typedef_t *feng);
static void FengFOC_CalculateManage_Task(FengFOC_SYSTEM_Typedef_t *feng);

// =============================== 电机控制函数(接口) =============================
static void Function_Motor_Start(void)
{
    Feng.status = MOTOR_STATUS_START;
}

static void Function_Motor_Stop(void)
{
    User_Motor_Pwm_Stop(); // 封波：关闭六路 PWM 输出，防止回 STANDBY 后保持最后占空比通电
    Feng.status = MOTOR_STATUS_STANDBY;
}

static void Function_Set_Ud_In(float Ud_in)
{
    Feng.foc.Ud_in = Ud_in;
}

static void Function_Set_Uq_In(float Uq_in)
{
    Feng.foc.Uq_in = Uq_in;
}

static void Function_Set_Target_Id(float Target_Id)
{
    Feng.foc.Target_Id = Target_Id;
}

static void Function_Set_Target_Iq(float Target_Iq)
{
    Feng.foc.Target_Iq = Target_Iq;
}

static void Function_Set_Target_MSpeed(float Target_MSpeed)
{
    Feng.foc.Target_MSpeed = Target_MSpeed;
}

static void Function_Set_Target_MAngle(float Target_MAngle)
{
    Feng.foc.Target_MAngle = Target_MAngle;
}

static void Function_Set_TxData(uint8_t Channel, float Data)
{
    Feng.transceive.tx.fdata[Channel] = Data;
}

// ============================= FengFOC版本代码(仅实现) ============================
static void Transfer_PID_Task(void *pid, float target, float feedback)
{
    PID_Typedef_t *PID = (PID_Typedef_t *)pid;
    PID->target = target;
    PID->feedback = feedback;
    /* 输出 PID->output */
    PID_Task(PID);
}

static void Transfer_LTD_Task(LTD_Typedef_t *ltd, float *output, float input)
{
    ltd->go.Input = input;
    LTD_Task(ltd);
    *output = ltd->go.Output;
}

static void Transfer_LPF_Task(LPF_Typedef_t *lpf, float input)
{
    lpf->filter.Input = input;
    /* 输出 lpf->filter.Output */
    LPF_Task(lpf);
}

static void Transfer_PLL_Task(PLL_Typedef_t *pll, uint8_t mode, uint8_t Poles, float input_Rad)
{
    if (mode == MOTOR_MODE_PosVelCur_THREE)
    {
        /* 位置环模式：PLL连续积分（可以超过2π） */
        pll->go.Error = input_Rad - Value_Normalize(pll->go.OutRe * Poles);
    }
    else
    {
        /* 非位置环模式：PLL输出归一化到 [0, 2π) */
        pll->go.Error = input_Rad - pll->go.OutRe * Poles;
    }

    /* 计算角度误差,始终归一化到 [-π, π) 范围 */
    /* (此处为绝对编码器提供角度运算) */
    Value_Correct(&pll->go.Error, pll->go.Error);

    /* 输出 pll->go.OutWe */
    /* 输出 pll->go.OutRe */
    PLL_Task(pll);
}

static void Transfer_Init(FengFOC_SYSTEM_Typedef_t *feng)
{
    /* 用户自定义控制器参数 */
    User_Motor_Pwm_Init();
    User_Motor_Parameter_Init(feng);
    User_Transfer_Parameter_Init(feng);
    feng->foc.sine = 0.0f;
    feng->foc.cosine = 1.0f;

    /* 电流环参数 */
    feng->transfer.Current_D.T = PMSM_RUN_T;
    feng->transfer.Current_Q.T = PMSM_RUN_T;
    PID_Init(&feng->transfer.Current_D);
    PID_Init(&feng->transfer.Current_Q);

    /* 转速环参数 */
    feng->transfer.Velocity.T = PMSM_RUN_T * feng->value.Response;
    PID_Init(&feng->transfer.Velocity);

    /* 位置环参数 */
    feng->transfer.Position.T = PMSM_RUN_T * feng->value.Response * feng->value.Response;
    PID_Init(&feng->transfer.Position);

    /* 滤波器参数 */
    feng->transfer.LPF_D.T = PMSM_RUN_T;
    feng->transfer.LPF_Q.T = PMSM_RUN_T;
    feng->transfer.LPF_encoder.T = PMSM_RUN_T;
    LPF_Init(&feng->transfer.LPF_D);
    LPF_Init(&feng->transfer.LPF_Q);
    LPF_Init(&feng->transfer.LPF_encoder);

    /* 锁相环参数 */
    feng->transfer.PLL_encoder.T = PMSM_RUN_T;
    PLL_Init(&feng->transfer.PLL_encoder);
    if (CONFIG_MOTOR_MODE == MOTOR_MODE_PosVelCur_THREE)
    {
        feng->transfer.PLL_encoder.is_position_mode = 1;
    }

    /* 最速控制参数 */
#if IS_LTD_MODE
    feng->transfer.LTD.T = PMSM_RUN_T;
    LTD_Init(&feng->transfer.LTD);
#endif
}

static void Transfer_Null(FengFOC_SYSTEM_Typedef_t *feng)
{
}

static void Current_Offset_Init(FengFOC_SYSTEM_Typedef_t *feng)
{
    feng->current.Current_offset0 = 0;
    feng->current.Current_offset1 = 0;

    /* 读 24 次电流取平均 = 零偏 */
    for (uint8_t i = 0; i < 24; i++)
    {
        feng->current.Current_offset0 += User_PhaseCurrent_Data_Get(0);
        feng->current.Current_offset1 += User_PhaseCurrent_Data_Get(1);
        User_Delay(1);
    }
    feng->current.Current_offset0 = feng->current.Current_offset0 / 24.0f;
    feng->current.Current_offset1 = feng->current.Current_offset1 / 24.0f;

    /* 计算电流最后增益：MCU 电压 / ADC 分辨率 * 放大器倍数 * 采样电阻阻值 */
    feng->current.Final_Gain = feng->motor.MCU_Voltage /
                               (feng->motor.ADC_Precision *
                                feng->motor.Amplifier *
                                feng->motor.Sampling_Rs);
}

static void Encoder_Offset_Init(FengFOC_SYSTEM_Typedef_t *feng)
{
/* 绝对式编码器：带有记忆功能，例如当前测得 30°，下次上电仍然是 30°（下电时机械不偏移的情况下） */
/* 增量式编码器：无记忆功能，每次上电后，都是从零开始 */

/* 零位标定 */
/* 目的：以转子 D 轴与定子 α 轴（A 相磁轴）重合的位置作为电气零点（θe=0）*/
/*      并记录重合时刻的编码器读数（即零偏 Real_Offset）*/
/*      运行时：机械角 = 编码器角 - 零偏；电气角 = (编码器角 - 零偏) × 极对数， */
/* 电机上会出现“两跳一松”——轴先跳到一个位置并吸住 0.5 s，再往回跳 90° 电角度吸住 0.5 s， */
/* 然后失电松开 0.5 s。跳动幅度很小（7 极对下 90° 电角度 = 12.9° 机械角），不会转圈 */

/* Q 轴强拖：转子拉到 Q 轴对齐位置，记录此时的编码器角 */
#if CONFIG_MOTOR == 0x00 // 2208 电机强拖电压
    feng->foc.Ud_in = 0.0f;
    feng->foc.Uq_in = 1.0f;
#elif CONFIG_MOTOR == 0x01 // 4006 电机强拖电压
    feng->foc.Ud_in = 0.0f;
    feng->foc.Uq_in = 0.4f;
#endif

    User_Delay(500);
    float Uq_offset = User_Encoder_radData_Get();

/* D 轴强拖：转子拉到 D 轴零位（角度钳制下矢量指向 A 相） */
#if CONFIG_MOTOR == 0x00 // 2208 电机强拖电压
    feng->foc.Ud_in = 1.0f;
    feng->foc.Uq_in = 0.0f;
#elif CONFIG_MOTOR == 0x01 // 4006 电机强拖电压
    feng->foc.Ud_in = 0.4f;
    feng->foc.Uq_in = 0.0f;
#endif
    User_Delay(500);

    /* 读 10 次编码器取平均 = 零偏 */
    feng->encoder.Real_Offset = 0.0f;
    for (uint8_t i = 0; i < 10; i++)
    {
        feng->encoder.Real_Offset += User_Encoder_radData_Get();
        User_Delay(1);
    }
    feng->encoder.Real_Offset = feng->encoder.Real_Offset / 10.0f;

    /* 两次强拖角度差判别电机方向（差归一到 [-π,π] 再比较） */
    feng->foc.Ud_in = 0.0f;
    feng->foc.Uq_in = 0.0f;
    feng->encoder.Real_Err = Uq_offset - feng->encoder.Real_Offset;
    Value_Correct(&feng->encoder.Real_Err, feng->encoder.Real_Err);
    if (feng->encoder.Real_Err <= 0.0f)
    {
        feng->motor.Motor_Dir = -1;
        feng->encoder.Real_Offset -= Value_2PI / (feng->motor.Poles * 3.0f);
    }
    else
    {
        feng->motor.Motor_Dir = 1;
    }
    User_Delay(500);
}

static void Current_Read(FengFOC_SYSTEM_Typedef_t *feng)
{
    /* 读取两相原始电流量 */
    float I1 = (User_PhaseCurrent_Data_Get(0) - feng->current.Current_offset0) *
               feng->current.Final_Gain * feng->motor.Current_Dir0;
    float I2 = (User_PhaseCurrent_Data_Get(1) - feng->current.Current_offset1) *
               feng->current.Final_Gain * feng->motor.Current_Dir1;
    /* 通过基尔霍夫定律计算第三相电流 */
    float I3 = -(I1 + I2);

    /* 通过电流相序和电机方向判断三相电流相序 */
    if (feng->motor.Current_Num == 0) // AB采样(判断电流相序和电机方向)
    {
        feng->current.Real_Ia = feng->motor.Motor_Dir == 1 ? I1 : I2;
        feng->current.Real_Ib = feng->motor.Motor_Dir == 1 ? I2 : I1;
        feng->current.Real_Ic = I3;
    }
    else if (feng->motor.Current_Num == 1) // AC采样(判断电流相序和电机方向)
    {
        feng->current.Real_Ia = feng->motor.Motor_Dir == 1 ? I1 : I3;
        feng->current.Real_Ib = feng->motor.Motor_Dir == 1 ? I3 : I1;
        feng->current.Real_Ic = I2;
    }
    else // BC采样(判断电流相序和电机方向)
    {
        feng->current.Real_Ia = feng->motor.Motor_Dir == 1 ? I3 : I1;
        feng->current.Real_Ib = feng->motor.Motor_Dir == 1 ? I1 : I3;
        feng->current.Real_Ic = I2;
    }
}

static void Current_Calculate(FengFOC_SYSTEM_Typedef_t *feng)
{
    /* 读取三相原始电流量 */
    Current_Read(feng);

    /* 三相电流变换到 DQ 轴电流 */
    float Id_Raw, Iq_Raw;
    Clark(feng->current.Real_Ia,
          feng->current.Real_Ib,
          feng->current.Real_Ic,
          &feng->current.Real_Ialpha,
          &feng->current.Real_Ibeta);
    Park(feng->current.Real_Ialpha,
         feng->current.Real_Ibeta,
         feng->foc.sine,
         feng->foc.cosine,
         &Id_Raw,
         &Iq_Raw);

    /* DQ 轴电流低通滤波 */
    Transfer_LPF_Task(&feng->transfer.LPF_D, Id_Raw);
    Transfer_LPF_Task(&feng->transfer.LPF_Q, Iq_Raw);
    feng->current.Real_Id = feng->transfer.LPF_D.filter.Output;
    feng->current.Real_Iq = feng->transfer.LPF_Q.filter.Output;
}

static float Encoder_Read(void)
{
    return User_Encoder_radData_Get();
}

static void Encoder_Virtual_Angle(FengFOC_SYSTEM_Typedef_t *feng)
{
#if CONFIG_MOTOR_MODE == MOTOR_MODE_VF_OPENLOOP
    /* VF 开环控制：U/F=K -> U=Uo+K*F，自行设定目标电压 Uq 和目标机械速度来计算并驱动电机 */
    feng->foc.Uq_in = feng->foc.Target_VF_Uq *             // 目标电压 Uq
                      (1.0f * (1.0f / 3.0f) +              // 起始电压（补偿低速电阻压降）
                       ((1.0f / 188.0f) * (2.0f / 3.0f)) * // 压频比 K：满压基准机械角速度 188 rad/s
                           feng->encoder.Real_MSpeed);     // 真实机械角速度

    /* 输入目标机械速度 ，输出速度环输入值，将其约束到渐近至目标值 */
    Transfer_LTD_Task(&feng->transfer.LTD,
                      &feng->foc.Speed_in,
                      feng->foc.Target_MSpeed);
    feng->encoder.Real_MSpeed = feng->foc.Speed_in; // 速度环输入值赋值给真实机械角速度
#elif CONFIG_MOTOR_MODE == MOTOR_MODE_IF_OPENLOOP
    /* IF 开环控制：I/F=K -> I=I0+K*F，自行设定目标电流 Iq 和目标机械速度来计算并驱动电机 */
    feng->foc.Target_Iq = feng->foc.Target_IF_Iq;

    /* 输入目标机械速度 ，输出速度环输入值，将其约束到渐近至目标值 */
    Transfer_LTD_Task(&feng->transfer.LTD,
                      &feng->foc.Speed_in,
                      feng->foc.Target_MSpeed);
    feng->encoder.Real_MSpeed = feng->foc.Speed_in; // 速度环输入值赋值给真实机械角速度
#endif
    /* 通过对机械角速度的积分，得到机械角度 */
    /* 梯形积分：机械角速度在一个控制周期 20kHz内的增量累加 */
    /* （本拍与上拍速度取平均）-> 机械角度，结果归一化到 [0,2π) */
    static float last_Real_MSpeed = 0.0f;
    Value_Rad_Integral(feng->encoder.Real_MSpeed,
                       last_Real_MSpeed,
                       PMSM_RUN_T,
                       &feng->encoder.Real_MAngle);
    last_Real_MSpeed = feng->encoder.Real_MSpeed; // 更新上一拍机械角速度

    /* 机械角度量转电角度量 */
    feng->encoder.Real_ESpeed = feng->encoder.Real_MSpeed * feng->motor.Poles;
    feng->encoder.Real_EAngle = Value_Normalize(feng->encoder.Real_MAngle * feng->motor.Poles);
}

static void Encoder_Sensor_Angle(FengFOC_SYSTEM_Typedef_t *feng)
{
    /* 读取编码器原始角度，仅作 PLL 输入 */
    float Real_MAngle_Raw = Encoder_Read();

    /* 锁相环运算机械角度 */
    Transfer_PLL_Task(&feng->transfer.PLL_encoder,
                      CONFIG_MOTOR_MODE, 1,
                      (Real_MAngle_Raw - feng->encoder.Real_Offset) *
                          feng->motor.Encoder_Dir);

    /* 低通滤波 */
    Transfer_LPF_Task(&feng->transfer.LPF_encoder,
                      feng->transfer.PLL_encoder.go.OutWe);

    /* 电机角度相关数值更新 */
    feng->encoder.Real_MSpeed = feng->transfer.LPF_encoder.filter.Output;
    feng->encoder.Real_MAngle = feng->transfer.PLL_encoder.go.OutRe;
    feng->encoder.Real_ESpeed = feng->encoder.Real_MSpeed * feng->motor.Poles;
    feng->encoder.Real_EAngle = Value_Normalize(feng->encoder.Real_MAngle * feng->motor.Poles);

    /* 速度输入值更新 */
    /* 若为普通速度控制不是“无感模式”，所以没有LTD */
    /* 若不是，速度环输入值等于由LTD渐进，不可阶跃 */
    feng->foc.Speed_in = feng->foc.Target_MSpeed;
}

static void Control_Current_SINGLE(FengFOC_SYSTEM_Typedef_t *feng)
{
    /* 电流环PI控制器计算 */
    Transfer_PID_Task(&feng->transfer.Current_D, feng->foc.Target_Id, feng->current.Real_Id);
    Transfer_PID_Task(&feng->transfer.Current_Q, feng->foc.Target_Iq, feng->current.Real_Iq);

    /* 电流环输出 */
    feng->foc.Ud_in = feng->transfer.Current_D.output;
    feng->foc.Uq_in = feng->transfer.Current_Q.output;

/* 结果输出到 Ud 和 Uq 给定(带前馈计算) */
#if CONFIG_CURRENT_FF
    feng->foc.Ud_in += Feedforward_CurrentD(feng->encoder.Real_ESpeed,
                                            feng->motor.identify.Lq,
                                            feng->current.Real_Iq);
    feng->foc.Uq_in += Feedforward_CurrentQ(feng->encoder.Real_ESpeed,
                                            feng->motor.identify.Ld,
                                            feng->current.Real_Id,
                                            feng->motor.identify.Flux);
#endif
}

static void Control_VelCur_DOUBLE(FengFOC_SYSTEM_Typedef_t *feng)
{
    static uint8_t Control_Count = 0;
    Control_Count++;

    /* 转速环 PI 控制计算 */
    if (Control_Count >= feng->value.Response)
    {
        /* 输入参数： 转速环参数，速度环输入值，真实机械角速度 */
        /* 控制器表仅实现 PID（索引 0）：配置 1~3 时 Value_Set 越界回落 0，仍用 PID */
        Control_Function[Value_Set(CONFIG_VELOCITY_CONTROL_MODE,
                                   CONTROL_PID, CONTROL_PID)](&feng->transfer.Velocity,
                                                              feng->foc.Speed_in,
                                                              feng->encoder.Real_MSpeed);
        feng->foc.Target_Iq = feng->transfer.Velocity.output;
        Control_Count = 0;
    }

    /* 计算速度环输出补偿(速度前馈量叠加) */
#if CONFIG_VELOCITY_FF
    feng->foc.Target_Iq += Feedforward_Velocity(feng->encoder.Real_MSpeed, feng->value.VelFF_Beta);
#endif

    /* 电流环 PI 控制器计算 */
    Transfer_PID_Task(&feng->transfer.Current_D, feng->foc.Target_Id, feng->current.Real_Id);
    Transfer_PID_Task(&feng->transfer.Current_Q, feng->foc.Target_Iq, feng->current.Real_Iq);
    /* 电流环输出 */
    feng->foc.Ud_in = feng->transfer.Current_D.output;
    feng->foc.Uq_in = feng->transfer.Current_Q.output;

/* 结果输出到 Ud 和 Uq 给定(带前馈计算) */
#if CONFIG_CURRENT_FF
    feng->foc.Ud_in += Feedforward_CurrentD(feng->encoder.Real_ESpeed,
                                            feng->motor.identify.Lq,
                                            feng->current.Real_Iq);
    feng->foc.Uq_in += Feedforward_CurrentQ(feng->encoder.Real_ESpeed,
                                            feng->motor.identify.Ld,
                                            feng->current.Real_Id,
                                            feng->motor.identify.Flux);
#endif
}

static void Control_PosVelCur_THREE(FengFOC_SYSTEM_Typedef_t *feng)
{
    static uint8_t Control_Count = 0;
    Control_Count++;

    /* 位置环 PD 控制器计算 */
    if (Control_Count >= (feng->value.Response * feng->value.Response))
    {
        Control_Function[Value_Set(CONFIG_VELOCITY_CONTROL_MODE,
                                   CONTROL_PID, CONTROL_PID)](&feng->transfer.Position,
                                                              feng->foc.Target_MAngle,
                                                              feng->encoder.Real_MAngle);
        Control_Count = 0;
        feng->foc.Target_MSpeed = feng->transfer.Position.output;
        feng->foc.Speed_in = feng->foc.Target_MSpeed;
        /* 位置环不是“无感模式”，所以没有 LTD */
    }

    /* 转速环 PI 控制器计算 */
    if (Control_Count % feng->value.Response == 0)
    {
        Control_Function[Value_Set(CONFIG_VELOCITY_CONTROL_MODE,
                                   CONTROL_PID, CONTROL_PID)](&feng->transfer.Velocity,
                                                              feng->foc.Target_MSpeed,
                                                              feng->encoder.Real_MSpeed);
        feng->foc.Target_Iq = feng->transfer.Velocity.output;
    }

    /* 电流环 PI 控制器计算 */
    Transfer_PID_Task(&feng->transfer.Current_D, feng->foc.Target_Id, feng->current.Real_Id);
    Transfer_PID_Task(&feng->transfer.Current_Q, feng->foc.Target_Iq, feng->current.Real_Iq);
    /* 电流环输出 */
    float Ud = feng->transfer.Current_D.output;
    float Uq = feng->transfer.Current_Q.output;

/* 结果输出到 Ud 和 Uq 给定(带前馈计算) */
#if CONFIG_CURRENT_FF
    Ud += Feedforward_CurrentD(feng->encoder.Real_ESpeed,
                               feng->motor.identify.Lq,
                               feng->current.Real_Iq);
    Uq += Feedforward_CurrentQ(feng->encoder.Real_ESpeed,
                               feng->motor.identify.Ld,
                               feng->current.Real_Id,
                               feng->motor.identify.Flux);
#endif

    feng->foc.Ud_in = Ud;
    feng->foc.Uq_in = Uq;
}

void Identify_Rs_Offline_Task(FengFOC_SYSTEM_Typedef_t *feng)
{
    Identify_Rs_Offline(&feng->motor.identify);
}

void Identify_Ls_Offline_Task(FengFOC_SYSTEM_Typedef_t *feng)
{
    feng->motor.identify.run.Input_Id = feng->current.Real_Id;
    feng->motor.identify.run.Input_Iq = feng->current.Real_Iq;
    feng->motor.identify.run.Input_We = feng->encoder.Real_ESpeed;
    uint8_t Step = feng->motor.identify.run.Step;
    Identify_Ls_Offline(&feng->motor.identify);
    if ((Step == 1) || (Step == 2))
    {
        feng->foc.Ud_in = feng->motor.identify.run.Output_Ud;
        feng->foc.Uq_in = feng->motor.identify.run.Output_Uq;
    }
}

void Identify_Flux_Offline_Task(FengFOC_SYSTEM_Typedef_t *feng)
{
    Identify_Flux_Offline(&feng->motor.identify);
}

void PwmDuty_Set(uint32_t Da, uint32_t Db, uint32_t Dc)
{
    User_PwmDuty_Set(Da, Db, Dc);
}

/**
 * @brief 通过 PWM 占空比驱动电机
 * @param feng 系统结构体指针
 * @param u_alpha 归一化后的 α 轴电压（已除以母线电压）
 * @param u_beta 归一化后的 β 轴电压（已除以母线电压）
 */
static void Pwm_Driver(FengFOC_SYSTEM_Typedef_t *feng, float u_alpha, float u_beta)
{
    float Da = 0.0f, Db = 0.0f, Dc = 0.0f;

    /* 限幅：矢量模长超 1/√3（SVPWM 线性区内切圆）时等比例缩放，保角度截幅 */
    Value_Vector_Limit(&u_alpha, &u_beta, Value_INV_SQRT3);

#if CONFIG_PWM_MODE == PWM_MODE_SPWM
    /* SPWM 调制：αβ 归一化电压 → 三相占空比（0~1） */
    FengFOC_SPWM(u_alpha, u_beta,
                 &Da, &Db, &Dc);
#elif CONFIG_PWM_MODE == PWM_MODE_SVPWM
    /* SVPWM 调制：αβ 归一化电压 → 三相占空比（0~1） */
    FengFOC_SVPWM(u_alpha, u_beta,
                  &Da, &Db, &Dc);
#endif

#if CONFIG_ENABLE_DEADZONE
    if (feng->status >= MOTOR_STATUS_IDLE) // 完成初始化和校准后才开启死区补偿
    {
        /* 死区补偿（梯形波·角度域）：θi 与 Δd 在函数内计算 */
        DeadZone_Task(&Da, &Db, &Dc,
                      feng->current.Real_Id, feng->current.Real_Iq,
                      feng->encoder.Real_EAngle);
    }
#endif

    /* 限幅：在归一化域做，边界是常数，上下限都防 */
    Value_Limit(&Da, 1.0f, 0.0f);
    Value_Limit(&Db, 1.0f, 0.0f);
    Value_Limit(&Dc, 1.0f, 0.0f);

    /* 更新占空比数值 */
    feng->foc.Da = Da;
    feng->foc.Db = Db;
    feng->foc.Dc = Dc;

    /* 判断 PWM 方向和电机方向，并进行反归一化：占空比 → CCR 计数值（量纲：计数） */
    uint32_t duty_a = 0, duty_b = 0, duty_c = 0;
    if (feng->motor.PWM_Dir == 1)
    {
        duty_a = (uint32_t)(feng->foc.Da * feng->motor.PWM_ARR);
        duty_b = (uint32_t)(feng->foc.Db * feng->motor.PWM_ARR);
        duty_c = (uint32_t)(feng->foc.Dc * feng->motor.PWM_ARR);
    }
    else if (feng->motor.PWM_Dir == -1)
    {
        duty_a = (uint32_t)((1.0f - feng->foc.Da) * feng->motor.PWM_ARR);
        duty_b = (uint32_t)((1.0f - feng->foc.Db) * feng->motor.PWM_ARR);
        duty_c = (uint32_t)((1.0f - feng->foc.Dc) * feng->motor.PWM_ARR);
    }
    /* 判断电机方向并修改，原理是AB相序交换 */
    if (feng->motor.Motor_Dir == -1)
    {
        uint32_t duty_temp = duty_a;
        duty_a = duty_b;
        duty_b = duty_temp;
    }

    PwmDuty_Set(duty_a, duty_b, duty_c);
}

// =============================== 通用数据层(代码实现) =============================
static void Vbus_and_Temp_Data_Get(FengFOC_SYSTEM_Typedef_t *feng)
{
    /* 更新母线电压数值*/
    if (User_Vbus_Data_Get() != Value_N_INF)
    {
        feng->foc.Real_Vbus = User_Vbus_Data_Get();
    }
    else
    {
        feng->foc.Real_Vbus = feng->motor.VBUS;
    }

    // /* 更新驱动器温度数值 */
    // if (User_Temperature_DataGet() != Value_N_INF){
    //     feng->foc.Real_Temp = User_Temperature_DataGet();
    // }
}

static void Status_Switch(FengFOC_SYSTEM_Typedef_t *feng)
{
    if (Feng.status < MOTOR_STATUS_IDLE)
    {
        return;
    }
}

static void ErrStatus_Handle(FengFOC_SYSTEM_Typedef_t *feng)
{
    MotorStatus_Task(&feng->status);
}

static void Status_Reset(FengFOC_SYSTEM_Typedef_t *feng)
{
    static uint8_t status = 0;
    if (status != feng->status)
    {
        if ((feng->status >= MOTOR_STATUS_ENCODER_ERROR) ||
            (feng->status == MOTOR_STATUS_STANDBY))
        {
            /* 电压给定归零 */
            feng->foc.Ud_in = 0.0f;
            feng->foc.Uq_in = 0.0f;

            /* 偏置数值归零 */
            feng->encoder.Real_Offset = 0.0f;
            feng->current.Current_offset0 = 0.0f;
            feng->current.Current_offset1 = 0.0f;

            /* 清零 Target 数值 */
            feng->foc.Target_Id = 0.0f;
            feng->foc.Target_Iq = 0.0f;
            feng->foc.Target_MSpeed = 0.0f;
            feng->foc.Target_MAngle = 0.0f;

            /* 给零位电机位置 */
            feng->foc.sine = 0.0f;
            feng->foc.cosine = 1.0f;

            float Ualpha = 0.0f, Ubeta = 0.0f;
            InversePark(0.0f, 0.0f,
                        0.0f, 1.0f,
                        &Ualpha, &Ubeta);
            Pwm_Driver(feng,
                       (Ualpha / feng->foc.Real_Vbus),
                       (Ubeta / feng->foc.Real_Vbus));
        }
        status = feng->status;
    }
}

static void Transmit_Normal_Task(FengFOC_SYSTEM_Typedef_t *feng)
{
    Transmit_Task(&feng->transceive.tx);
}

static void Receive_Normal_Task(FengFOC_SYSTEM_Typedef_t *feng)
{
    Receive_Task(&feng->transceive.rx);
}

// ============================= FengFOC汇总函数(仅实现) ============================
static void FengFOC_InitManage_Task(FengFOC_SYSTEM_Typedef_t *feng)
{
    if (feng->status == MOTOR_STATUS_START) // 处于开始初始化状态
    {
        Transfer_Init(feng);       // 初始化传递函数
        Current_Offset_Init(feng); // 初始化电流偏移
        Encoder_Offset_Init(feng); // 初始化编码器偏移，零位标定

        /* MOTOR_STATUS_INITIALIZING，部分权限开启 */
        /* SVPWM/SPWM使能，电流计算使能，编码器运算使能 */
        /* 此时，用户无电机控制权 */
        feng->status = MOTOR_STATUS_INITIALIZING; // 初始化中

        /* 电机相电阻参数辨识 */
        Identify_Rs_Offline_Task(feng);

        /* MOTOR_STATUS_CALIBRATING，所有权限开启 */
        /* SVPWM/SPWM使能，电流计算使能，编码器运算使能，电机零位钳制关闭 */
        /* 此时，用户无电机控制权 */
        feng->status = MOTOR_STATUS_CALIBRATING; // 校准中

        /* 电机磁链参数辨识 */
        Identify_Flux_Offline_Task(feng);

        /* MOTOR_STATUS_IDLE，所有权限开启 */
        /* SVPWM/SPWM使能，电流计算使能，编码器运算使能，控制器使能 */
        /* 此时，用户交接...拿到电机控制权 */
        feng->status = MOTOR_STATUS_IDLE; // 空闲
    }
}

static void FengFOC_StatusManage_Task(FengFOC_SYSTEM_Typedef_t *feng)
{
    Vbus_and_Temp_Data_Get(feng); // 更新母线电压和驱动器温度

    Status_Switch(feng); // 切换状态

    ErrStatus_Handle(feng); // 处理错误状态
}

static void FengFOC_CalculateManage_Task(FengFOC_SYSTEM_Typedef_t *feng)
{
    /* SVPWM/SPWM使能，电流计算使能，编码器运算使能 */
    if (feng->status >= MOTOR_STATUS_INITIALIZING)
    {
        /* 电机相线和各轴电流计算 */
        Current_Calculate(feng);
        /* 电机角度和角速度计算 */
        Encoder_Calculate[Value_Set(CONFIG_MOTOR_MODE,
                                    MOTOR_MODE_PosVelCur_THREE,
                                    MOTOR_MODE_VF_OPENLOOP)](feng);
        /* 计算正弦和余弦值（只需要计算一次），用于 Park（逆）变换 */
        FastSinCos(feng->encoder.Real_EAngle, &feng->foc.sine, &feng->foc.cosine);
    }

    /* 电机零位钳制 */
    if ((feng->status == MOTOR_STATUS_START) || (feng->status == MOTOR_STATUS_INITIALIZING))
    {
        /* 电机零位钳制 */
        feng->foc.sine = 0.0f;
        feng->foc.cosine = 1.0f;
    }

    /* 电机 DQ 轴电感参数辨识 */
    if ((feng->status >= MOTOR_STATUS_START) && (feng->status <= MOTOR_STATUS_CALIBRATING))
    {
        Identify_Ls_Offline_Task(feng);
    }

    /* 编码器运算使能，控制器使能 */
    if (feng->status >= MOTOR_STATUS_IDLE)
    {
        Control_Calculate[Value_Set(CONFIG_MOTOR_MODE,
                                    MOTOR_MODE_PosVelCur_THREE,
                                    MOTOR_MODE_VF_OPENLOOP)](feng);
    }

    /* SVPWM/SPWM 使能 */
    if (feng->status >= MOTOR_STATUS_START)
    {
        /* 帕克逆变换，将 d-q 坐标系转换为 alpha-beta 坐标系 */
        InversePark(feng->foc.Ud_in, feng->foc.Uq_in, feng->foc.sine, feng->foc.cosine,
                    &feng->foc.Ualpha, &feng->foc.Ubeta);
        /* 通过 PWM 占空比驱动电机，并将 αβ 坐标系的电压转换为占空比后进行归一化：电压 → 占空比（量纲：无量纲 0~1） */
        /* 归一化基准用实测母线电压 Real_Vbus */
        Pwm_Driver(feng, feng->foc.Ualpha / feng->foc.Real_Vbus,
                   feng->foc.Ubeta / feng->foc.Real_Vbus);
    }
}

/**
 * @brief 高优先级环入口，由定时器中断回调调用
 */
void FengFOC_HighPriority_Task(void)
{
    /* ISR标志位开启，代表 High_Loop 正在执行 */
    /* 如果 Low_Loop 抢断控制权，则对方会退出 */
    Feng.flag.in_PWM_Calc_ISR = 1;

    if (Feng.status < MOTOR_STATUS_ENCODER_ERROR)
    {
        /* 计算编码器和电流，运算 PID 并执行 PWM 调制 */
        FengFOC_CalculateManage_Task(&Feng);
    }

    /* 如果出现错误状态，在此清零参数 */
    Status_Reset(&Feng);

    /* 计算正常计算结束赋值为 0 */
    Feng.flag.in_PWM_Calc_ISR = 0;
}

/**
 * @brief 低优先级环入口，由 TIM2 中断回调调用（见 app_callback.c），主循环不调用
 */
void FengFOC_LowPriority_Task(void)
{

    /* ISR 标志位开启，PWM 计算中断正在执行 */
    /* 则会在此时跳过当前 Low_Loop 函数 */
    if (Feng.flag.in_PWM_Calc_ISR)
    {
        return;
    }

    FengFOC_StatusManage_Task(&Feng);
}

/**
 * @brief FOC 主循环，轮询调用：上电首圈初始化，之后按标志位触发打印
 */
void FengFOC_Main_Task(void)
{
    /* 上电即初始化的函数 */
    static uint8_t count = 0;
    if (count == 0)
    {
        Transmit_Init(&Feng.transceive.tx);
        User_Peripheral_Init();
        Feng.Func_MotorStart();
        count ^= 1;
    }

    /* 喂狗，主循环活着即续命；高环风暴饿死主循环或系统锁死时无人喂狗，超时复位自愈 */
    HAL_IWDG_Refresh(&hiwdg);

    /* 接收到开启电机才初始化的函数 */
    FengFOC_InitManage_Task(&Feng);

    /* 发送数据 */
    Transmit_Normal_Task(&Feng);
    /* 接收数据 */
    Receive_Normal_Task(&Feng);
}

#ifndef __USERDATA_SHELL_H__
#define __USERDATA_SHELL_H__

/* Shell 用户命令接口：仿照 UserData 模式，用户自定义命令全部写在本文件
 * 使用方法：
 *   1. 照抄一组 User_<命令名> / User_<命令名>_Get 函数，改成你的命令行为
 *   2. 在下方 User_Cmd_Dict 表中登记：命令名 / 设置回调 / 查询回调 / help 说明
 *   3. 重新编译烧录即可，help 会列出你的命令（Desc 带 "(user)" 标记）
 * 命令分两类（与内建命令行为一致）：
 *   可设置命令："命令名 数值" -> 调用 User_<命令名>(value)   （设置）
 *               "命令名"      -> 打印 User_<命令名>_Get()    （查询当前值）
 *   仅查询命令：Callback 填 NULL，删掉 User_<命令名> 设置函数即可；
 *               "命令名" 打印查询值，"命令名 数值" 提示 read-only
 * 注意：命令名区分大小写；与内建命令重名时内建命令优先
 */

#include "FengFOC.h"

/* =================== 用户命令实现(设置/查询) ================== */

/**
 * @brief 示例命令 "Vbus" 的查询路径（无参数执行时调用）
 * @return 实时母线电压，单位 V
 * @note  查询类命令没有设置路径：表里 Callback 填 NULL，无需 User_Vbus 函数
 */
static inline float User_Vbus_Get(void)
{
    return Feng.foc.Real_Vbus; // 访问 Feng 全局结构体的写法示例
}

/* ---------- PID 参数调节（4 环 × Kp/Ki/Kd） ----------
 * 说明：Ki/Kd 参与运算的离散系数（I_num、D_b0/D_a1）由 PID_Init 预计算，
 *       直接改 Feng.transfer.XXX.Ki 不会生效，所以设置后必须重调 PID_Init；
 *       PID_Init 会顺带清零积分/微分历史（旧参数积出的积分本就该作废）。
 */

/* 电流 D 轴环 */
static inline void User_CurDKp(float value)
{
    Feng.transfer.Current_D.Kp = value;
    PID_Init(&Feng.transfer.Current_D); // 重算离散系数，新参数立即生效
}
static inline float User_CurDKp_Get(void)
{
    return Feng.transfer.Current_D.Kp;
}

static inline void User_CurDKi(float value)
{
    Feng.transfer.Current_D.Ki = value;
    PID_Init(&Feng.transfer.Current_D);
}
static inline float User_CurDKi_Get(void)
{
    return Feng.transfer.Current_D.Ki;
}

static inline void User_CurDKd(float value)
{
    Feng.transfer.Current_D.Kd = value;
    PID_Init(&Feng.transfer.Current_D);
}
static inline float User_CurDKd_Get(void)
{
    return Feng.transfer.Current_D.Kd;
}

/* 电流 Q 轴环 */
static inline void User_CurQKp(float value)
{
    Feng.transfer.Current_Q.Kp = value;
    PID_Init(&Feng.transfer.Current_Q);
}
static inline float User_CurQKp_Get(void)
{
    return Feng.transfer.Current_Q.Kp;
}

static inline void User_CurQKi(float value)
{
    Feng.transfer.Current_Q.Ki = value;
    PID_Init(&Feng.transfer.Current_Q);
}
static inline float User_CurQKi_Get(void)
{
    return Feng.transfer.Current_Q.Ki;
}

static inline void User_CurQKd(float value)
{
    Feng.transfer.Current_Q.Kd = value;
    PID_Init(&Feng.transfer.Current_Q);
}
static inline float User_CurQKd_Get(void)
{
    return Feng.transfer.Current_Q.Kd;
}

/* 速度环 */
static inline void User_VelKp(float value)
{
    Feng.transfer.Velocity.Kp = value;
    PID_Init(&Feng.transfer.Velocity);
}
static inline float User_VelKp_Get(void)
{
    return Feng.transfer.Velocity.Kp;
}

static inline void User_VelKi(float value)
{
    Feng.transfer.Velocity.Ki = value;
    PID_Init(&Feng.transfer.Velocity);
}
static inline float User_VelKi_Get(void)
{
    return Feng.transfer.Velocity.Ki;
}

static inline void User_VelKd(float value)
{
    Feng.transfer.Velocity.Kd = value;
    PID_Init(&Feng.transfer.Velocity);
}
static inline float User_VelKd_Get(void)
{
    return Feng.transfer.Velocity.Kd;
}

/* 位置环 */
static inline void User_PosKp(float value)
{
    Feng.transfer.Position.Kp = value;
    PID_Init(&Feng.transfer.Position);
}
static inline float User_PosKp_Get(void)
{
    return Feng.transfer.Position.Kp;
}

static inline void User_PosKi(float value)
{
    Feng.transfer.Position.Ki = value;
    PID_Init(&Feng.transfer.Position);
}
static inline float User_PosKi_Get(void)
{
    return Feng.transfer.Position.Ki;
}

static inline void User_PosKd(float value)
{
    Feng.transfer.Position.Kd = value;
    PID_Init(&Feng.transfer.Position);
}
static inline float User_PosKd_Get(void)
{
    return Feng.transfer.Position.Kd;
}

/* ===================== 用户命令登记表 ===================== */

/**
 * @brief 用户命令字典：Feng_Shell.c 在内建命令之后查找此表
 * @note  本文件只被 Feng_Shell.c 包含，不要 include 到其他 .c 中
 */
static SHELL_CMD_Typedef_t User_Cmd_Dict[] = {
    {"Vbus", 0, NULL, User_Vbus_Get, "(user)   bus voltage, V (read-only)"},

    /* PID 参数调节（4 环 × Kp/Ki/Kd，设置后自动重算离散系数） */
    {"CurDKp", 0, User_CurDKp, User_CurDKp_Get, "<value>  (user) current-d loop Kp"},
    {"CurDKi", 0, User_CurDKi, User_CurDKi_Get, "<value>  (user) current-d loop Ki"},
    {"CurDKd", 0, User_CurDKd, User_CurDKd_Get, "<value>  (user) current-d loop Kd"},
    {"CurQKp", 0, User_CurQKp, User_CurQKp_Get, "<value>  (user) current-q loop Kp"},
    {"CurQKi", 0, User_CurQKi, User_CurQKi_Get, "<value>  (user) current-q loop Ki"},
    {"CurQKd", 0, User_CurQKd, User_CurQKd_Get, "<value>  (user) current-q loop Kd"},
    {"VelKp", 0, User_VelKp, User_VelKp_Get, "<value>  (user) velocity loop Kp"},
    {"VelKi", 0, User_VelKi, User_VelKi_Get, "<value>  (user) velocity loop Ki"},
    {"VelKd", 0, User_VelKd, User_VelKd_Get, "<value>  (user) velocity loop Kd"},
    {"PosKp", 0, User_PosKp, User_PosKp_Get, "<value>  (user) position loop Kp"},
    {"PosKi", 0, User_PosKi, User_PosKi_Get, "<value>  (user) position loop Ki"},
    {"PosKd", 0, User_PosKd, User_PosKd_Get, "<value>  (user) position loop Kd"},
};

#define USER_CMD_COUNT (sizeof(User_Cmd_Dict) / sizeof(User_Cmd_Dict[0]))

#endif

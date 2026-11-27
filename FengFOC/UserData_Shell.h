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

/* ===================== 用户命令登记表 ===================== */

/**
 * @brief 用户命令字典：Feng_Shell.c 在内建命令之后查找此表
 * @note  本文件只被 Feng_Shell.c 包含，不要 include 到其他 .c 中
 */
static SHELL_CMD_Typedef_t User_Cmd_Dict[] = {
    {"Vbus", 0, NULL, User_Vbus_Get, "(user)   bus voltage, V (read-only)"},
};

#define USER_CMD_COUNT (sizeof(User_Cmd_Dict) / sizeof(User_Cmd_Dict[0]))

#endif

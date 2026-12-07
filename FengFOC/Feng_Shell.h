#ifndef __FENG_SHELL_H__
#define __FENG_SHELL_H__

#include "Feng_Config.h"

#define SHELL_LENGTH 128U // 命令行最大长度，单位字节（含结束符）

#define SHELL_HISTORY_DEPTH 8U // 历史命令保存条数

#define SHELL_RX_SIZE 256U // 接收环形缓冲区大小，单位字节（须为 2 的幂）

// ====== 串口工作模式(同一时刻只有一种输出) ======
#define SHELL_MODE_STREAM  0x00 // 波形流(发送 JustFloat 帧，不回显，仅识别整行命令 "shell")
#define SHELL_MODE_TERMINAL 0x01 // 终端(行编辑与命令执行，JustFloat 帧暂停)

typedef void (*ShellCallback)(float value);

typedef struct
{
    char *Name;
    uint8_t Args;
    ShellCallback Callback; // 设置回调，填 NULL 表示只读命令（带参数执行时提示 read-only）
    float (*Getter)(void);  // 读取当前值，命令不带参数时输出
    const char *Desc;       // help 输出里的用法与说明
} SHELL_CMD_Typedef_t;

typedef struct
{
    uint8_t mode;      // 当前串口工作模式，取 SHELL_MODE_*
    uint8_t esc_state; // 方向键转义序列解析状态，0 空闲 1 已收到 ESC 2 已收到 ESC[
    uint8_t last_char; // 上一个收到的字符，用于跳过 \r\n 里的 \n

    char input_buffer[SHELL_LENGTH]; // 当前正在编辑的命令行
    uint16_t index;                  // 已输入的字符数

    char history[SHELL_HISTORY_DEPTH][SHELL_LENGTH]; // 历史命令，下标越大越新
    uint8_t history_count;                           // 已保存的历史命令条数
    uint8_t history_browsing;                        // 是否正在翻看历史，0 否 1 是
    uint8_t history_view;                            // 正在查看的历史命令下标
} SHELL_Typedef_t;

extern SHELL_Typedef_t Shell; // 系统全局结构体

void Shell_Init(void);
void Shell_PushBytes(const uint8_t *data, uint16_t size);
void Shell_Task(void);

#endif

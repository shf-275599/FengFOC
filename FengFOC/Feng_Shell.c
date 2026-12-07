#include "Feng_Shell.h"

#include "FengFOC.h"
#include "UserData_Function.h"
#include "UserData_Shell.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SHELL_PROMPT "FengFOC> " // 终端提示符

#define CMD_COUNT (sizeof(Cmd_Dict) / sizeof(Cmd_Dict[0])) // 指令字典条数

/* 终端按键编码 */
#define SHELL_KEY_CTRL_C 0x03U    // Ctrl+C，清空当前行
#define SHELL_KEY_BACKSPACE 0x08U // 退格（部分终端发送）
#define SHELL_KEY_ESC 0x1BU       // ESC，方向键转义序列的前缀
#define SHELL_KEY_DELETE 0x7FU    // 退格（多数终端发送）

SHELL_Typedef_t Shell; // 系统全局结构体

static uint8_t rx_buffer[SHELL_RX_SIZE]; // 接收环形缓冲区
static volatile uint16_t rx_head;        // 写下标，仅中断里更新
static uint16_t rx_tail;                 // 读下标，仅主循环里更新

static void Handle_Motor(float value)
{
    if (value <= 0.0f)
    {
        Feng.Func_MotorStop();
    }
    else
    {
        Feng.Func_MotorStart();
    }
}

static void Handle_Speed(float value)
{
    Feng.Func_Set_Target_MSpeed(value);
}

static void Handle_Position(float value)
{
    Feng.Func_Set_Target_MAngle(value);
}

static void Handle_Id(float value)
{
    Feng.Func_Set_Target_Id(value);
}

static void Handle_Iq(float value)
{
    Feng.Func_Set_Target_Iq(value);
}

static void Handle_Ud(float value)
{
    Feng.Func_Set_Ud_In(value);
}

static void Handle_Uq(float value)
{
    Feng.Func_Set_Uq_In(value);
}

// =============================== 读取当前值(指令字典用) =============================
/* Motor：待机与故障锁定之外的状态都视为运行中 */
static float Handle_Motor_Get(void)
{
    uint8_t is_running = (uint8_t)((Feng.status > MOTOR_STATUS_STANDBY) &&
                                   (Feng.status < MOTOR_STATUS_ENCODER_ERROR));
    return (is_running != 0U) ? 1.0f : 0.0f;
}

static float Handle_Speed_Get(void)
{
    return Feng.foc.Target_MSpeed;
}

static float Handle_Position_Get(void)
{
    return Feng.foc.Target_MAngle;
}

static float Handle_Id_Get(void)
{
    return Feng.foc.Target_Id;
}

static float Handle_Iq_Get(void)
{
    return Feng.foc.Target_Iq;
}

static float Handle_Ud_Get(void)
{
    return Feng.foc.Ud_in;
}

static float Handle_Uq_Get(void)
{
    return Feng.foc.Uq_in;
}

// 动态可修改的指令字典（预留 hash_val 位置为 0）
SHELL_CMD_Typedef_t Cmd_Dict[] = {
    {"Motor", 0, Handle_Motor, Handle_Motor_Get, "<1|0>    1 start, 0 stop"},
    {"Speed", 0, Handle_Speed, Handle_Speed_Get, "<value>  target mechanical speed, rad/s"},
    {"Position", 0, Handle_Position, Handle_Position_Get, "<value>  target mechanical angle, rad"},
    {"Id", 0, Handle_Id, Handle_Id_Get, "<value>  target d-axis current, A"},
    {"Iq", 0, Handle_Iq, Handle_Iq_Get, "<value>  target q-axis current, A"},
    {"Ud", 0, Handle_Ud, Handle_Ud_Get, "<value>  d-axis voltage, V"},
    {"Uq", 0, Handle_Uq, Handle_Uq_Get, "<value>  q-axis voltage, V"},
};

static void Shell_PrintPrompt(SHELL_Typedef_t *shell)
{
    printf("%s", SHELL_PROMPT);
}

// =============================== 串口模式切换(互斥) =============================
/* 切到波形流模式：之后的 JustFloat 帧由 Transmit_Task 恢复发送 */
static void Shell_EnterStream(SHELL_Typedef_t *shell)
{
    shell->mode = SHELL_MODE_STREAM;
    shell->esc_state = 0U;
    shell->index = 0U;
    shell->input_buffer[0] = '\0';
    shell->history_browsing = 0U;
}

/**
 * @brief   切到终端模式：先等正在发送的最后一帧波形发完，再打印横幅和提示符
 * @param   shell   shell 结构体指针
 * @note    帧未发完时轮询写 TDR 会清掉 TC 标志，HAL 的发送完成中断不再触发，
 *          gState 卡在 BUSY_TX，之后 DMA 发送全部返回 HAL_BUSY；一帧 0.78ms，故最多等 2ms
 */
static void Shell_EnterTerminal(SHELL_Typedef_t *shell)
{
    shell->mode = SHELL_MODE_TERMINAL;

    uint32_t tick = HAL_GetTick();
    while ((huart3.gState != HAL_UART_STATE_READY) &&
           ((HAL_GetTick() - tick) < 2U))
    {
    }

    printf("\r\nFengFOC shell: type \"exit\" to back to waveform.\r\n");
    Shell_PrintPrompt(shell);
}

// =============================== 终端模式(行编辑与命令) =============================
/* help：列出内建命令、用户命令和指令字典，说明字段取自指令字典 */
static void Shell_PrintHelp(void)
{
    printf("%-10s %s\r\n", "help", "show this help");
    printf("%-10s %s\r\n", "exit", "back to waveform stream");
    for (uint8_t i = 0U; i < CMD_COUNT; i++)
    {
        printf("%-10s %s\r\n", Cmd_Dict[i].Name, Cmd_Dict[i].Desc);
    }
    for (uint8_t i = 0U; i < USER_CMD_COUNT; i++)
    {
        printf("%-10s %s\r\n", User_Cmd_Dict[i].Name, User_Cmd_Dict[i].Desc);
    }
    printf("%-10s %s\r\n", "note", "a command without value shows its current one");
}

/* 数值转文本：最多三位小数，去掉末尾的 0；不依赖浮点 printf（工程链接的 nano.specs 未开启 %f） */
static void Shell_PrintNumber(float value)
{
    float abs_value = (value < 0.0f) ? -value : value;
    unsigned int integer = (unsigned int)abs_value;
    unsigned int fraction = (unsigned int)((abs_value - (float)integer) * 1000.0f + 0.5f);
    uint8_t decimals = 3U;
    uint8_t i;
    char digits[4];

    if (fraction >= 1000U)
    {
        /* 小数部分四舍五入后进位 */
        fraction -= 1000U;
        integer++;
    }
    while ((fraction != 0U) && ((fraction % 10U) == 0U))
    {
        fraction /= 10U;
        decimals--;
    }
    if (fraction == 0U)
    {
        decimals = 0U;
    }

    /* 小数位从右往左逐位生成 */
    i = decimals;
    digits[i] = '\0';
    while (i > 0U)
    {
        i--;
        digits[i] = (char)('0' + (fraction % 10U));
        fraction /= 10U;
    }
    printf("%s%u%s%s", ((value < 0.0f) && ((decimals != 0U) || (integer != 0U))) ? "-" : "",
           integer, (decimals == 0U) ? "" : ".", digits);
}

/* 数值命令的反馈：verb 取 "set to"（设置生效值）或 "is"（查询当前值） */
static void Shell_PrintValue(const char *name, const char *verb, float value)
{
    printf("%s %s ", name, verb);
    Shell_PrintNumber(value);
    printf("\r\n");
}

/* 解析并执行一行命令："命令名 数值" 为设置，"命令名" 单独出现为查询当前值 */
static void Shell_ProcessLine(SHELL_Typedef_t *shell)
{
    /* 就地切分：命令名后的第一个空格改为结束符，其后为数值字符串 */
    char *arg = shell->input_buffer;
    while ((*arg != '\0') && (*arg != ' '))
    {
        arg++;
    }
    if (*arg == ' ')
    {
        *arg++ = '\0';
        while (*arg == ' ')
        {
            arg++;
        }
    }
    char *end;
    float value = strtof(arg, &end);

    const char *name = shell->input_buffer;
    if (strcmp(name, "exit") == 0)
    {
        Shell_EnterStream(shell);
        return;
    }
    if (strcmp(name, "help") == 0)
    {
        Shell_PrintHelp();
        return;
    }

    /* 命令查找：内建命令表在前（重名时内建优先），用户命令表在后（UserData_Shell.h） */
    SHELL_CMD_Typedef_t *const cmd_tables[] = {Cmd_Dict, User_Cmd_Dict};
    const uint8_t cmd_counts[] = {(uint8_t)CMD_COUNT, (uint8_t)USER_CMD_COUNT};
    for (uint8_t t = 0U; t < (uint8_t)(sizeof(cmd_tables) / sizeof(cmd_tables[0])); t++)
    {
        for (uint8_t i = 0U; i < cmd_counts[t]; i++)
        {
            if (strcmp(name, cmd_tables[t][i].Name) == 0)
            {
                uint8_t is_query = (uint8_t)(*arg == '\0'); // 不带参数：查询当前值

                /* 数值之后不允许再有其他字符，例如 "Speed abc" 不执行 */
                if ((!is_query) && (*end != '\0'))
                {
                    printf("%s: invalid value \"%s\"\r\n", name, arg);
                    return;
                }

                /* 只读命令（无设置回调）：仅支持查询，带参数时提示只读 */
                if (cmd_tables[t][i].Callback == NULL)
                {
                    if (is_query)
                    {
                        Shell_PrintValue(name, "is", cmd_tables[t][i].Getter());
                    }
                    else
                    {
                        printf("%s: read-only command\r\n", name);
                    }
                    return;
                }

                /* Motor 是开关量，反馈用文字 */
                if (strcmp(name, "Motor") == 0)
                {
                    if (is_query)
                    {
                        printf("Motor is %s\r\n", (cmd_tables[t][i].Getter() != 0.0f) ? "running" : "stopped");
                    }
                    else
                    {
                        cmd_tables[t][i].Callback(value);
                        printf("Motor %s\r\n", (value > 0.0f) ? "started" : "stopped");
                    }
                    return;
                }

                if (is_query)
                {
                    Shell_PrintValue(name, "is", cmd_tables[t][i].Getter());
                }
                else
                {
                    cmd_tables[t][i].Callback(value);
                    Shell_PrintValue(name, "set to", value);
                }
                return;
            }
        }
    }
    printf("%s: command not found\r\n", name);
}

/* 把刚执行的命令存入历史：已满时挤掉最旧的一条 */
static void Shell_SaveHistory(SHELL_Typedef_t *shell)
{
    if (shell->history_count < SHELL_HISTORY_DEPTH)
    {
        shell->history_count++;
    }
    else
    {
        for (uint8_t i = 0U; i < (SHELL_HISTORY_DEPTH - 1U); i++)
        {
            strcpy(shell->history[i], shell->history[i + 1U]);
        }
    }
    strcpy(shell->history[shell->history_count - 1U], shell->input_buffer);
    shell->history_browsing = 0U;
}

/* 用 line 替换当前行并整行重绘（\033[K 清除光标到行尾的旧内容） */
static void Shell_RedrawLine(SHELL_Typedef_t *shell, const char *line)
{
    strcpy(shell->input_buffer, line);
    shell->index = (uint16_t)strlen(line);
    printf("\r\033[K%s%s", SHELL_PROMPT, shell->input_buffer);
}

/* ↑：翻到更旧的一条历史命令 */
static void Shell_HistoryUp(SHELL_Typedef_t *shell)
{
    if (shell->history_count == 0U)
    {
        return;
    }
    if (shell->history_browsing == 0U)
    {
        shell->history_browsing = 1U;
        shell->history_view = shell->history_count - 1U;
    }
    else if (shell->history_view > 0U)
    {
        shell->history_view--;
    }
    else
    {
        return; // 已是最旧一条
    }
    Shell_RedrawLine(shell, shell->history[shell->history_view]);
}

/* ↓：翻到更新的一条历史命令，越过最新一条则回到空行 */
static void Shell_HistoryDown(SHELL_Typedef_t *shell)
{
    if (shell->history_browsing == 0U)
    {
        return;
    }
    if (shell->history_view < (shell->history_count - 1U))
    {
        shell->history_view++;
        Shell_RedrawLine(shell, shell->history[shell->history_view]);
    }
    else
    {
        shell->history_browsing = 0U;
        Shell_RedrawLine(shell, "");
    }
}

/* 回车：有内容则存入历史并执行，然后打印提示符（exit 切走后不再打印） */
static void Shell_ExecuteLine(SHELL_Typedef_t *shell)
{
    printf("\r\n");
    if (shell->index > 0U)
    {
        Shell_SaveHistory(shell);
        Shell_ProcessLine(shell);
        shell->index = 0U;
        shell->input_buffer[0] = '\0';
    }
    if (shell->mode == SHELL_MODE_TERMINAL)
    {
        Shell_PrintPrompt(shell);
    }
}

/* 终端模式逐字符处理：回显、退格、回车、Ctrl+C、↑↓ 历史 */
static void Shell_ProcessTerminalChar(SHELL_Typedef_t *shell, uint8_t ch)
{
    /* 方向键转义序列 ESC [ A/B 的后两个字节 */
    if (shell->esc_state == 1U)
    {
        shell->esc_state = (ch == '[') ? 2U : 0U;
        return;
    }
    if (shell->esc_state == 2U)
    {
        shell->esc_state = 0U;
        if (ch == 'A')
        {
            Shell_HistoryUp(shell);
        }
        else if (ch == 'B')
        {
            Shell_HistoryDown(shell);
        }
        return;
    }

    uint8_t skip = (uint8_t)((ch == '\n') && (shell->last_char == '\r'));
    shell->last_char = ch;
    if (skip)
    {
        return;
    }

    if ((ch == '\r') || (ch == '\n'))
    {
        Shell_ExecuteLine(shell);
    }
    else if ((ch == SHELL_KEY_BACKSPACE) || (ch == SHELL_KEY_DELETE))
    {
        if (shell->index > 0U)
        {
            shell->index--;
            shell->input_buffer[shell->index] = '\0';
            printf("\b \b");
        }
    }
    else if (ch == SHELL_KEY_CTRL_C)
    {
        printf("^C\r\n");
        shell->index = 0U;
        shell->input_buffer[0] = '\0';
        shell->history_browsing = 0U;
        Shell_PrintPrompt(shell);
    }
    else if (ch == SHELL_KEY_ESC)
    {
        shell->esc_state = 1U;
    }
    else if ((ch >= 0x20U) && (ch < 0x7FU))
    {
        if (shell->index < (SHELL_LENGTH - 1U))
        {
            shell->input_buffer[shell->index] = (char)ch;
            shell->index++;
            shell->input_buffer[shell->index] = '\0';
            printf("%c", ch);
        }
        else
        {
            /* 行满：提示并重绘，已输入内容保留 */
            printf("\r\nline too long\r\n%s%s", SHELL_PROMPT, shell->input_buffer);
        }
    }
}

// =============================== 波形流模式(仅识别 "shell") =============================
/* 波形流模式逐字符处理：不回显，只在收到整行 "shell" 时切到终端模式 */
static void Shell_ProcessStreamChar(SHELL_Typedef_t *shell, uint8_t ch)
{
    shell->last_char = ch;
    if ((ch == '\r') || (ch == '\n'))
    {
        uint8_t is_shell = (uint8_t)(strcmp(shell->input_buffer, "shell") == 0);
        shell->index = 0U;
        shell->input_buffer[0] = '\0';
        if (is_shell)
        {
            Shell_EnterTerminal(shell);
        }
    }
    else if (shell->index < (SHELL_LENGTH - 1U))
    {
        shell->input_buffer[shell->index] = (char)ch;
        shell->index++;
        shell->input_buffer[shell->index] = '\0';
    }
}

// =============================== 初始化与主循环 =============================
/**
 * @brief   shell 初始化：关闭 stdout 缓冲
 * @note    提示符、按键回显、退格、历史重绘都不带换行符，默认的行缓冲会把它们压到
 *          下一次输出 \n 才发出；须在任何 printf 之前调用
 */
void Shell_Init(void)
{
    (void)setvbuf(stdout, NULL, _IONBF, 0U);
}

/**
 * @brief   将串口收到的字节压入接收环形缓冲区，由 Shell_Task 取出处理
 * @param   data    本次收到的数据起始地址
 * @param   size    本次收到的字节数
 * @note    仅在中断上下文调用；缓冲区满时丢弃多出的字节
 */
void Shell_PushBytes(const uint8_t *data, uint16_t size)
{
    for (uint16_t i = 0U; i < size; i++)
    {
        uint16_t next = (rx_head + 1U) & (SHELL_RX_SIZE - 1U);
        if (next == rx_tail)
        {
            break;
        }
        rx_buffer[rx_head] = data[i];
        rx_head = next;
    }
}

/**
 * @brief   shell 主循环：取出接收缓冲区的字节，按当前串口模式逐个处理
 * @note    仅在主循环调用，内部使用 printf，不可重入
 */
void Shell_Task(void)
{
    while (rx_tail != rx_head)
    {
        uint8_t ch = rx_buffer[rx_tail];
        rx_tail = (rx_tail + 1U) & (SHELL_RX_SIZE - 1U);

        if (Shell.mode == SHELL_MODE_STREAM)
        {
            Shell_ProcessStreamChar(&Shell, ch);
        }
        else
        {
            Shell_ProcessTerminalChar(&Shell, ch);
        }
    }
}
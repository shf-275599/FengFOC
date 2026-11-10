#include "mylog.h"
#include <stdarg.h>
#include <stdio.h>

/**
 * @brief   按级别输出一条日志行，行格式：\033[0m<色>[<级别>][<模块>] <正文>\033[0m\r\n，
 *          正文按 printf 风格格式化，最终经 __io_putchar 从 USART3 输出
 * @param   level   日志级别，取 LOG_LEVEL_ERROR/WARN/INFO/DEBUG；
 *                  高于编译期 LOG_LEVEL 或低于 LOG_LEVEL_ERROR 时直接返回，不输出
 * @param   module  模块名，显示在行首 "[<模块>]" 内
 * @param   format  printf 风格格式串，后接对应的可变参数
 * @note    仅限非中断上下文调用：内部使用 printf/vprintf，不可重入
 */
void log_write(int level, const char *module, const char *format, ...)
{
    const char *color;
    const char *name;
    va_list args;

    if (level > LOG_LEVEL || level < LOG_LEVEL_ERROR)
        return;

    switch (level)
    {
    case LOG_LEVEL_ERROR:
        name = "E";
        color = "\033[1;31m";
        break;
    case LOG_LEVEL_WARN:
        name = "W";
        color = "\033[1;33m";
        break;
    case LOG_LEVEL_DEBUG:
        name = "D";
        color = "\033[0;36m";
        break;
    default:
        name = "I";
        color = "\033[0;32m";
        break;
    }

    printf("\033[0m%s[%s][%s] ", color, name, module);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\033[0m\r\n");
}

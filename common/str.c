/**
 * @file    str.c
 * @brief   字符串工具的实现。标识符命名要求见 str.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-06
 * @version 1.0.0
 */

#include "str.h"
#include <stdio.h>
#include <stddef.h>
#include <stdarg.h>
#include "error_code.h"

/* TODO([姓名], 2026-12-04): 按 str.h 登记的清单实现函数体。
 *   文件私有的辅助函数与变量一律 s_ 前缀（表 10-3 静态行）；
 *   读一行只用 fgets，不得出现 gets / strcpy / strcat / sprintf（规范（七））。 */

int str_format(char *const dest, int cap, const char *fstr, ...)
{
    if (dest == NULL) {
        return ERR_NULL_PTR;
    }
    va_list args;
    va_start(args, fstr);
    int rc = snprintf(dest, cap, fstr, args);
    va_end(args);
    if (rc < 0) {
        return ERR_INVALID_ARG;
    } else if (rc >= cap) {
        return ERR_BUF_SMALL;
    } else {
        return ERR_OK;
    }
}

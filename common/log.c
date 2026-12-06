/**
 * @file    log.c
 * @brief   运行日志的实现。标识符命名要求见 log.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-06
 * @version 1.0.0
 */

#include "log.h"
#include <stddef.h>
#include <stdio.h>
#include <time.h>
#include "error_code.h"
#include "error_msg.h"

/* 文件级句柄：static + g_ 前缀，仅本文件可见（表 10-3 全局行）。
 * TODO([姓名], 2026-12-04): 在此定义 static FILE *g_log_fp; 并在 log_init 中赋值，
 *   log_close 中关闭后置 NULL。定义与初始化随实现一并完成，本骨架不写。 */

/* TODO([姓名], 2026-12-04): 按 log.h 登记的清单实现函数体。
 *   每条记录含 __func__ 与行号（表 10-6「错误不得静默」的排查侧）；
 *   打开日志失败时降级到 stderr，不得调用 exit / abort（表 10-6「禁止进程退出」）。 */

static FILE *g_log_fp = NULL;

int log_init(const char *log_path)
{
    if (log_path == NULL) {
        return ERR_INVALID_ARG;
    }
    g_log_fp = fopen(log_path, "a");
    if (g_log_fp == NULL) {
        g_log_fp = stderr;
        err_print_action(ERR_IO, "日志文件不能打开");
    }
    return ERR_OK;
}

int log_save(const char *p_func, int line, int err_code, const char *p_note)
{
    if (p_func == NULL) {
        return ERR_BAD_STATE;
    }
    time_t now = time(NULL);
    char time_text[30];
    strftime(time_text, sizeof(time_text), "%Y-%m-%d %H:%M:%S", localtime(&now));
    if (g_log_fp == stderr) {
        fprintf(g_log_fp, "%s %s\n", 
            time_text, p_note == NULL ? "-" : p_note);
    } else {
        fprintf(g_log_fp, "%s %s: %d [%d] %s\n", 
            time_text, p_func, line, err_code, p_note == NULL ? "-" : p_note);
    }
    fflush(g_log_fp);
    return ERR_OK;
}

int log_close(void)
{
    if (g_log_fp != NULL && g_log_fp != stderr) {
        fclose(g_log_fp);
    }
    g_log_fp = NULL;
    return ERR_OK;
}

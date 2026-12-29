/**
 * @file    log.c
 * @brief   运行日志的实现。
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

static FILE *g_log_fp = NULL;    /* 仅本文件可见 */

/**
 * @brief  打开日志文件，供后续 log_save 写入。
 * @param[in]  log_path  日志文件路径，不可为 NULL
 * @return  ERR_OK 已打开或已降级到 stderr；ERR_INVALID_ARG log_path 为 NULL
 * @note    打开失败时不退出进程：降级到 stderr，并在屏幕上给一次警告。
 */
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

/**
 * @brief  写一条日志记录。
 * @param[in]  p_func    调用方的函数名，通常传 __func__
 * @param[in]  line      调用方的行号，通常传 __LINE__
 * @param[in]  err_code  错误码，写入记录便于检索
 * @param[in]  p_note    附注，为 NULL 时记为"-"
 * @return  ERR_OK 已写入；ERR_BAD_STATE p_func 为 NULL
 * @note    降级到 stderr 时只写时间与附注，不写函数名与错误码：
 *          stderr 上没有锁定日志格式的必要，少这一层反而更好读；
 *          未调用 log_init 时按降级模式写入 stderr。
 */
int log_save(const char *p_func, int line, int err_code, const char *p_note)
{
    if (p_func == NULL) {
        return ERR_BAD_STATE;
    }
    if (g_log_fp == NULL) {
        g_log_fp = stderr;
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

/**
 * @brief  关闭日志句柄并把指针置 NULL。
 * @return  ERR_OK 总是成功
 * @note    降级到 stderr 时不关闭 stderr，只清空句柄，防止二次关闭。
 */
int log_close(void)
{
    if (g_log_fp != NULL && g_log_fp != stderr) {
        fclose(g_log_fp);
    }
    g_log_fp = NULL;
    return ERR_OK;
}

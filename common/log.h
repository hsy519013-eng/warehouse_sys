/**
 * @file    log.h
 * @brief   运行日志：面向排查的细节（函数名、行号、错误码）落盘。
 * @author  黄硕
 * @date    2026-12-06
 * @version 1.0.0
 */

#ifndef WMS_LOG_H
#define WMS_LOG_H

#include <stddef.h>

/* 打开日志文件；失败时降级到 stderr，不退出进程 */
int log_init(const char *log_path);

/* 写一条记录：时间 + 函数名 + 行号 + 错误码 + 附注 */
int log_save(const char *p_func, int line, int err_code, const char *p_note);

/* 关闭日志句柄并把指针置 NULL */
int log_close(void);

#endif /* WMS_LOG_H */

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

int log_init(const char *log_path);
int log_save(const char *p_func, int line, int err_code, const char *p_note);
int log_close(void);

#endif /* WMS_LOG_H */

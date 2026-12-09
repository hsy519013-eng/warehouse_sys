/**
 * @file    error_msg.h
 * @brief   错误码转面向用户的中文短句。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 */

#ifndef WMS_ERROR_MSG_H
#define WMS_ERROR_MSG_H

#include <stddef.h>

/* 把返回码转成中文短句写入 msg 缓冲，超容返回 ERR_BUF_SMALL */
int err_format(int err_code, char *msg, int cap);

/* 在控制台按【警告】前缀打印错误短句 */
int err_print(int err_code);

/* 在控制台按【警告】前缀打印，并在短句后拼上操作名 */
int err_print_action(int err_code, const char *action);

#endif /* WMS_ERROR_MSG_H */

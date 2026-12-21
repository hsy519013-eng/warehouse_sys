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

int err_format(int err_code, char *msg, int cap);
int err_print(int err_code);
int err_print_action(int err_code, const char *action);

#endif /* WMS_ERROR_MSG_H */

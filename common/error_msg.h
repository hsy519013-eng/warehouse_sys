/**
 * @file    error_msg.h
 * @brief   错误码转面向用户的中文短句。原 error_handle 模块拆分产物之一。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    原文件 error_handle.c 中的 handle 不在表 10-3 动词白名单内，且它实际承担
 *          两件事：错误码转中文（本模块，err_）与写运行日志（common/log.h，log_）。
 *          表 10-6「文案分层」要求这两件事分开，故拆成两个模块，名字各归其位。
 */

#ifndef WMS_ERROR_MSG_H
#define WMS_ERROR_MSG_H

#include <stddef.h>

/*
 * 命名约定（表 10-3 函数行）
 *   前缀 err_ + 白名单动词 + 名词（注意：err_ 小写是函数/变量前缀，
 *   ERR_ 大写是返回码枚举，两者大小写即层级，不得混写）
 *   禁止：err_handle / err_deal / err_process（均不在白名单）
 *
 * 待登记函数
 *   err_format    把返回码转成中文短句写入 msg 缓冲，超容返回 ERR_BUF_SMALL
 *   err_print     在控制台按【警告】前缀打印（规范（七）禁用 ANSI 颜色转义）
 */

/* 把返回码转成中文短句写入 msg 缓冲，超容返回 ERR_BUF_SMALL */
int err_format(int err_code, char *msg, int cap);

/* 在控制台按【警告】前缀打印 */
int err_print(int err_code);

int err_print_action(int err_code, const char *action);

#endif /* WMS_ERROR_MSG_H */

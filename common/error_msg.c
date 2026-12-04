/**
 * @file    error_msg.c
 * @brief   错误码转中文短句的实现。标识符命名要求见 error_msg.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "error_msg.h"

#include <stddef.h>

/* TODO([姓名], 2026-12-04): 按 error_msg.h 登记的清单实现函数体。
 *   msg 缓冲容量取 WMS_MSG_CAP，写入前先 memset 为 0（表 10-6「出参先置默认」）；
 *   中文短句面向用户，不带错误码数字与函数名——那些归 log_save。 */

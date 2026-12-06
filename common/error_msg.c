/**
 * @file    error_msg.c
 * @brief   错误码转中文短句的实现。标识符命名要求见 error_msg.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "error_msg.h"
#include <stddef.h>
#include <stdio.h>
#include "error_code.h"
#include "config.h"

/* TODO([姓名], 2026-12-04): 按 error_msg.h 登记的清单实现函数体。
 *   msg 缓冲容量取 WMS_MSG_CAP，写入前先 memset 为 0（表 10-6「出参先置默认」）；
 *   中文短句面向用户，不带错误码数字与函数名——那些归 log_save。 */

int err_format(int err_code, char *msg, int cap)
{
    if (err_code > WMS_NUM_HIGH_LIMIT || err_code < WMS_NUM_LOW_LIMIT || cap > WMS_NUM_HIGH_LIMIT) {
        return ERR_OVERFLOW;
    }
    if (msg == NULL) {
        return ERR_NULL_PTR;
    }
    if (cap <= 0) {
        return ERR_INVALID_ARG;
    }
    char *msg_temp = NULL;
    msg[0] = '\0';
    switch (err_code)
    {
    case ERR_OK:
        msg_temp = "成功";
        break;
    case ERR_NULL_PTR:
        msg_temp = "空指针入参";
        break;
    case ERR_INVALID_ARG:
        msg_temp = "参数越界或格式非法";
        break;
    case ERR_OVERFLOW:
        msg_temp = "数字可能溢出";
        break;
    case ERR_NOT_FOUND:
        msg_temp = "记录不存在";
        break;
    case ERR_BAD_STATE:
        msg_temp = "当前状态不允许该操作";
        break;
    case ERR_DUP_KEY:
        msg_temp = "主键重复";
        break;
    case ERR_NO_PERM:
        msg_temp = "权限不足";
        break;
    case ERR_STOCK_SHORT:
        msg_temp = "库存不足";
        break;
    case ERR_IO:
        msg_temp = "文件读写失败";
        break;
    case ERR_NO_MEM:
        msg_temp = "内存分配失败";
        break;
    case ERR_BUF_SMALL:
        msg_temp = "出参缓冲不足";
        break;
    case ERR_CONFIG:
        msg_temp = "配置项缺失或非法";
        break;
    default:
        return ERR_INVALID_ARG;
    }
    return str_format(msg, cap, "%s", msg_temp);
}

int err_print(int err_code)
{
    char msg[WMS_MSG_CAP] = "";
    int rc = err_format(err_code, msg, WMS_MSG_CAP);
    if (ERR_OK != rc) {
        printf("[警告]\a未知错误");
        return rc;
    }
    printf("[警告]\a%s", msg);
    return ERR_OK;
}

int err_print_action(int err_code, const char *action)
{
    char msg[WMS_MSG_CAP] = "";
    int rc = err_format(err_code, msg, WMS_MSG_CAP);
    if (ERR_OK != rc) {
        printf("[警告]\a未知错误");
        return rc;
    }
    if (action == NULL) {
        printf("[警告]\a%s", msg);
    } else {
        printf("[警告]\a%s : %s", msg, action);
    }
    return ERR_OK;
}
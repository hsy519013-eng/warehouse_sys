/**
 * @file    error_msg.c
 * @brief   错误码转中文短句的实现。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "error_msg.h"
#include <stddef.h>
#include <stdio.h>
#include "error_code.h"
#include "config.h"
#include "str.h"

/**
 * @brief  把返回码转成中文短句写入 msg 缓冲。
 * @param[in]  err_code  错误码，取自 error_code.h
 * @param[out] msg       接收中文短句的缓冲，写入前先置为空串
 * @param[in]  cap       msg 的容量（字节，含结尾 '\0'）
 * @return  ERR_OK 成功；ERR_NULL_PTR msg 为空指针；
 *          ERR_INVALID_ARG cap 不为正，或 err_code 无对应文案；
 *          ERR_OVERFLOW err_code 或 cap 超出允许上限；
 *          ERR_BUF_SMALL 短句长度超出 cap
 * @note    文案面向用户，不带错误码数字与函数名——那些归 log_save。
 */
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

/**
 * @brief  把错误码转成中文短句，按【警告】前缀打到控制台。
 * @param[in]  err_code  错误码，取自 error_code.h
 * @return  ERR_OK 已打印；其余为 err_format 的失败码，此时只打印兜底提示
 * @note    短句取不到时屏幕只给"未知错误"，细节交给 log_save。
 */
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

/**
 * @brief  把错误码转成中文短句，拼上操作名后按【警告】前缀打印。
 * @param[in]  err_code  错误码，取自 error_code.h
 * @param[in]  action    正在执行的操作名，如"添加仓库"；为 NULL 时不拼操作名
 * @return  ERR_OK 已打印；其余为 err_format 的失败码，此时只打印兜底提示
 * @note    打印格式固定为「短句 : 操作名」，前缀与冒号由本函数统一给出。
 */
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

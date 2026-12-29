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
 * @param[out] msg       接收中文短句的缓冲；成功时写入完整短句，ERR_BUF_SMALL 时写入截断内容
 * @param[in]  cap       msg 的容量（字节，含结尾 '\0'）
 * @return  ERR_OK 成功；ERR_NULL_PTR msg 为空指针；
 *          ERR_INVALID_ARG cap 不为正，或 err_code 无对应文案；
 *          ERR_OVERFLOW err_code 超出允许上下限或 cap 超过上限；
 *          ERR_BUF_SMALL 短句长度超出 cap
 * @note    文案面向用户，不带错误码数字与函数名——那些归 log_save。
 */
int err_format(int err_code, char *msg, int cap)
{
    if (err_code > WMS_NUM_HIGH_LIMIT(int) || err_code < WMS_NUM_LOW_LIMIT(int) || cap > WMS_NUM_HIGH_LIMIT(int)) {
        return ERR_OVERFLOW;
    }
    if (msg == NULL) {
        return ERR_NULL_PTR;
    }
    if (cap <= 0) {
        return ERR_INVALID_ARG;
    }
    int rc = ERR_OK;
    switch (err_code)
    {
    case ERR_OK:
        rc = str_format(msg, cap, "%s", "成功");
        break;
    case ERR_NULL_PTR:
        rc = str_format(msg, cap, "%s", "空指针入参");
        break;
    case ERR_INVALID_ARG:
        rc = str_format(msg, cap, "%s", "参数越界或格式非法");
        break;
    case ERR_OVERFLOW:
        rc = str_format(msg, cap, "%s", "数字可能溢出");
        break;
    case ERR_NOT_FOUND:
        rc = str_format(msg, cap, "%s", "记录不存在");
        break;
    case ERR_BAD_STATE:
        rc = str_format(msg, cap, "%s", "当前状态不允许该操作");
        break;
    case ERR_DUP_KEY:
        rc = str_format(msg, cap, "%s", "主键重复");
        break;
    case ERR_NO_PERM:
        rc = str_format(msg, cap, "%s", "权限不足");
        break;
    case ERR_STOCK_SHORT:
        rc = str_format(msg, cap, "%s", "库存不足");
        break;
    case ERR_IO:
        rc = str_format(msg, cap, "%s", "文件读写失败");
        break;
    case ERR_NO_MEM:
        rc = str_format(msg, cap, "%s", "内存分配失败");
        break;
    case ERR_BUF_SMALL:
        rc = str_format(msg, cap, "%s", "出参缓冲不足");
        break;
    case ERR_CONFIG:
        rc = str_format(msg, cap, "%s", "配置项缺失或非法");
        break;
    case ERR_LINES_EXCEED:
        rc = str_format(msg, cap, "%s", "表行数量达到上限");
        break;
    default:
        return ERR_INVALID_ARG;
    }
    return rc;
}

/**
 * @brief  把错误码转成中文短句，按【警告】前缀打到控制台。
 * @param[in]  err_code  错误码，取自 error_code.h
 * @return  ERR_OK 已打印；其余为 err_format 的失败码，此时只打印兜底提示
 * @note    短句取不到时只打印【警告】未知错误；本函数不写日志，细节由调用方另行 log_save。
 */
int err_print(int err_code)
{
    char msg[WMS_MSG_CAP] = "";
    int rc = err_format(err_code, msg, WMS_MSG_CAP);
    if (ERR_OK != rc) {
        printf("[警告]\a未知错误\n");
        return rc;
    }
    printf("[警告]\a%s\n", msg);
    return ERR_OK;
}

/**
 * @brief  把错误码转成中文短句，拼上操作名后按【警告】前缀打印。
 * @param[in]  err_code  错误码，取自 error_code.h
 * @param[in]  action    正在执行的操作名，如"添加仓库"；为 NULL 时不拼操作名
 * @return  ERR_OK 已打印；其余为 err_format 的失败码，此时只打印兜底提示
 * @note    action 非 NULL 时格式为「短句 : 操作名」，前缀与冒号由本函数统一给出。
 */
int err_print_action(int err_code, const char *action)
{
    char msg[WMS_MSG_CAP] = "";
    int rc = err_format(err_code, msg, WMS_MSG_CAP);
    if (ERR_OK != rc) {
        printf("[警告]\a未知错误\n");
        return rc;
    }
    if (action == NULL) {
        printf("[警告]\a%s\n", msg);
    } else {
        printf("[警告]\a%s : %s\n", msg, action);
    }
    return ERR_OK;
}

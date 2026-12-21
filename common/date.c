/**
 * @file    date.c
 * @brief   日期解析与格式化的实现。标识符命名要求见 date.h 顶部注释块。
 * @author  赵敏
 * @date    2026-12-21
 * @version 1.0.0
 */

#include "date.h"
#include <stddef.h>
// 阅读并使用文件下的函数写当前文件：
#include "types.h"
#include "config.h"
#include "error_code.h"
#include "str.h"
#include "num.h"


// 以下为ai生成的，仅供参考，按自己的思路写
/*
 * 实现须知（编码时按此四条落地）
 *   1. 包含清单（实现时按需补，谁用谁包含；本文件现在无函数体，故一条都不写）：
 *        <stddef.h>   size_t
 *        types.h      Date
 *        error_code.h ERR_NULL_PTR / ERR_INVALID_ARG / ERR_BUF_SMALL
 *        config.h     WMS_DATE_LEN
 *        str.h        str_len / str_copy / str_format
 *        num.h        num_parse_int（数字段不得用 atoi / sscanf 绕过 num 模块）
 *   2. 公开函数只做纯解析/格式化/校验：不读 stdin、不 printf、不读写文件；
 *      控制台录入由调用方 str_load 取一行后传入，失败文案由调用方 err_print_action 打印。
 *   3. date_parse 先校验总长与 p_text[4]、p_text[7] 为 '-'，再用 str_copy 切出
 *      年(0~3)、月(5~6)、日(8~9) 三段交 num_parse_int，最后调 date_validate；
 *      任何一步失败返回 ERR_INVALID_ARG，出参不得留下半截结果。
 *   4. date_format 按 "%04d-%02d-%02d" 走 str_format；cap 小于 WMS_DATE_LEN 先返回
 *      ERR_BUF_SMALL。闰年判断与每月天数只作文件私有：static 函数/数组一律 s_ 前缀，
 *      闰年判断按布尔语义命名 s_is_leap_year，表用 s_days_in_month。
 */

// 下面写函数定义：（可以参考其他文件的函数写法）


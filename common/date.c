/**
 * @file    date.c
 * @brief   日期解析与格式化的实现。标识符命名要求见 date.h 顶部注释块。
 * @author  赵敏
 * @date    2026-12-21
 * @version 1.0.0
 */

#include "date.h"
#include <stddef.h>
#include "types.h"
#include "config.h"
#include "error_code.h"
#include "str.h"
#include "num.h"

static const int s_days_in_month[13] = 
{
    0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

static int s_is_leap_year(int year);
static int s_parse_number(const char *p_text, int start, int end, int *p_value);

/**
 * @brief  判断年份是否为闰年。
 * @param[in]  year  公历年份，须为正整数
 * @return  1 是闰年；0 不是闰年
 * @note    能被 4 整除且不能被 100 整除，或能被 400 整除。
 */
static int s_is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

/**
 * @brief  截取文本 [start, end] 闭区间并解析为整数。
 * @param[in]  p_text   源文本，不可为 NULL
 * @param[in]  start    起始下标（0 起）
 * @param[in]  end      结束下标（含）
 * @param[out] p_value  接收解析结果
 * @return  ERR_OK 成功；ERR_INVALID_ARG 截取或解析失败
 * @note    先落到局部 char 缓冲再交 num_parse_int，不直接把文本偏移传给解析函数。
 */
static int s_parse_number(const char *p_text, int start, int end, int *p_value)
{
    char part_text[11];
    int rc = str_copy(part_text, p_text, start, end);
    if (rc != ERR_OK) {
        return ERR_INVALID_ARG;
    }
    rc = num_parse_int(part_text, p_value);
    if (rc != ERR_OK) {
        return ERR_INVALID_ARG;
    }
    return ERR_OK;
}

/**
 * @brief  校验 Date 的年月日是否为真实存在的日期（含闰年 2 月）。
 * @param[in]  p_date  待校验日期，不可为 NULL
 * @return  ERR_OK 合法；ERR_NULL_PTR 入参为空；ERR_INVALID_ARG 年月日越界或不存在
 */
int date_validate(const Date *p_date)
{
    if (p_date == NULL) {
        return ERR_NULL_PTR;
    }
    if (p_date->year < 1 || p_date->month < 1 || p_date->month > 12) {
        return ERR_INVALID_ARG;
    }
    int max_day = s_days_in_month[p_date->month];
    if (p_date->month == 2 && s_is_leap_year(p_date->year)) {
        max_day = 29;
    }
    if (p_date->day < 1 || p_date->day > max_day) {
        return ERR_INVALID_ARG;
    }
    return ERR_OK;
}

/**
 * @brief  把 "YYYY-MM-DD" 文本解析为 Date 并校验日历合法性。
 * @param[in]  p_text  日期文本，格式固定为 YYYY-MM-DD，不可为 NULL
 * @param[out] p_date  接收解析结果；失败时各字段保持 0
 * @return  ERR_OK 成功；ERR_NULL_PTR 入参为空；ERR_INVALID_ARG 格式错、非数字或日期不存在
 * @note    所有失败路径均不向出参写入半截结果；数值转换统一走 num_parse_int。
 */
int date_parse(const char *p_text, Date *p_date)
{
    if (p_text == NULL || p_date == NULL) {
        return ERR_NULL_PTR;
    }
    p_date->year = 0;
    p_date->month = 0;
    p_date->day = 0;
    if (str_len(p_text) != WMS_DATE_LEN - 1 || p_text[4] != '-' || p_text[7] != '-') {
        return ERR_INVALID_ARG;
    }
    int year = 0;
    int month = 0;
    int day = 0;
    if (s_parse_number(p_text, 0, 3, &year) != ERR_OK ||
        s_parse_number(p_text, 5, 6, &month) != ERR_OK ||
        s_parse_number(p_text, 8, 9, &day) != ERR_OK) {
        return ERR_INVALID_ARG;
    }
    Date parsed = {year, month, day};
    int rc = date_validate(&parsed);
    if (rc != ERR_OK) {
        return rc;
    }
    *p_date = parsed;
    return ERR_OK;
}

/**
 * @brief  把 Date 格式化为 "YYYY-MM-DD"。
 * @param[in]  p_date  待格式化日期，不可为 NULL
 * @param[out] p_dest  接收结果的缓冲，失败时保持空串
 * @param[in]  cap     p_dest 的容量（字节，含结尾 '\0'）
 * @return  ERR_OK 成功；ERR_NULL_PTR 入参为空；ERR_BUF_SMALL 容量不足；
 *          ERR_INVALID_ARG 日期非法
 */
int date_format(const Date *p_date, char *p_dest, int cap)
{
    if (p_date == NULL || p_dest == NULL) {
        return ERR_NULL_PTR;
    }
    p_dest[0] = '\0';
    if (cap < WMS_DATE_LEN) {
        return ERR_BUF_SMALL;
    }
    if (date_validate(p_date) != ERR_OK) {
        return ERR_INVALID_ARG;
    }
    return str_format(p_dest, cap, "%04d-%02d-%02d",
        p_date->year, p_date->month, p_date->day);
}

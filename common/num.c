/**
 * @file    num.c
 * @brief   数值解析与格式化的实现。标识符命名要求见 num.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "num.h"
#include <stddef.h>
#include <stdlib.h>
#include <math.h>
#include "error_code.h"
#include "str.h"
#include "config.h"

/**
 * @brief  返回两个整数中的较小值。
 * @param[in]  left   第一个整数
 * @param[in]  right  第二个整数
 * @return  较小值
 */
int num_min_int(int left, int right)
{
    return left < right ? left : right;
}

/**
 * @brief  返回两个整数中的较大值。
 * @param[in]  left   第一个整数
 * @param[in]  right  第二个整数
 * @return  较大值
 */
int num_max_int(int left, int right)
{
    return left > right ? left : right;
}

/**
 * @brief  返回两个浮点数中的较小值。
 * @param[in]  left   第一个浮点数
 * @param[in]  right  第二个浮点数
 * @return  较小值
 */
double num_min_double(double left, double right)
{
    return left < right ? left : right;
}

/**
 * @brief  返回两个浮点数中的较大值。
 * @param[in]  left   第一个浮点数
 * @param[in]  right  第二个浮点数
 * @return  较大值
 */
double num_max_double(double left, double right)
{
    return left > right ? left : right;
}

/**
 * @brief  带误差阈值地比较两个 double。
 * @param[in]  left   左值
 * @param[in]  right  右值
 * @param[in]  eps    误差阈值，|left - right| < eps 视为相等
 * @return  0 相等；1 left 大于 right；-1 left 小于 right
 */
int num_cmp_double(double left, double right, double eps)
{
    if (fabs(left - right) < eps) {
        return 0;
    } else if (left > right) {
        return 1;
    } else {
        return -1;
    }
}

/**
 * @brief  统计整数的十进制位数。
 * @param[in]  num  待统计的整数
 * @return  位数；num 为 0 时返回 0
 * @note    负数不单独取绝对值，直接循环整除 10（C99 向零截断）计数。
 */
int num_len(int num)
{
    int len = 0;
    while (num) {
        len++;
        num /= 10;
    }
    return len;
}

/**
 * @brief  把文本解析为十进制整数（允许首尾空白与可选负号）。
 * @param[in]  text     待解析文本
 * @param[out] p_value  解析结果，不可为 NULL；进入时先置 0，失败时可能保留已解析的部分值
 * @return  ERR_OK 成功；ERR_NULL_PTR text 为 NULL；ERR_NO_MEM 临时缓冲分配失败；
 *          ERR_INVALID_ARG 空串、仅有负号或含非数字字符；ERR_OVERFLOW 超出范围
 * @note    逐字符累加计算，不调用 atoi；不检查 p_value 为 NULL，也不接受 '+' 号。
 */
int num_parse_int(const char *text, int *p_value)
{
    if (text == NULL) {
        return ERR_NULL_PTR;
    }
    char *num_text = (char*)malloc(sizeof(char) * str_len(text) + 1);
    if (num_text == NULL) {
        return ERR_NO_MEM;
    }
    str_copy(num_text, text, 0, -1);
    str_trim(num_text);
    int len = str_len(num_text);
    int is_neg = 0;
    int has_digit = 0;
    int is_overflow = 0;
    long long value = 0;
    *p_value = 0;
    if (len == 0) {
        free(num_text);
        num_text = NULL;
        return ERR_INVALID_ARG;
    }
    for (int i = 0; i < len; i++) {
        if (i == 0 && num_text[i] == '-') {
            is_neg = 1;
            continue;
        }
        if (num_text[i] >= '0' && num_text[i] <= '9') {
            has_digit = 1;
            if (!is_overflow) {
                value = value * 10 + num_text[i] - '0';
                if (value > -(long long)WMS_NUM_LOW_LIMIT(int)) {
                    is_overflow = 1;
                }
            }
        } else {
            free(num_text);
            num_text = NULL;
            return ERR_INVALID_ARG;
        }
    }
    if (num_text != NULL) {
        free(num_text);
        num_text = NULL;
    }
    if (!has_digit) {
        return ERR_INVALID_ARG;
    }
    if (is_overflow) {
        return ERR_OVERFLOW;
    }
    if (is_neg) {
        value = -value;
    }
    if (value > WMS_NUM_HIGH_LIMIT(int) || value < WMS_NUM_LOW_LIMIT(int)) {
        return ERR_OVERFLOW;
    }
    *p_value = (int)value;
    return ERR_OK;
}

/**
 * @brief  把文本解析为十进制浮点数（允许首尾空白、可选负号与一个小数点）。
 * @param[in]  text     待解析文本
 * @param[out] p_value  解析结果，不可为 NULL；进入时先置 0，失败时可能保留已解析的部分值
 * @return  ERR_OK 成功；ERR_NULL_PTR text 为 NULL；ERR_NO_MEM 临时缓冲分配失败；
 *          ERR_INVALID_ARG 空串、仅有负号或小数点、多个小数点或含非法字符；ERR_OVERFLOW 超出范围
 * @note    整数与小数部分逐字符累加，不调用 atof；不检查 p_value 为 NULL，也不接受 '+' 号。
 */
int num_parse_double(const char *text, double *p_value)
{
    if (text == NULL) {
        return ERR_NULL_PTR;
    }
    char *num_text = (char*)malloc(sizeof(char) * str_len(text) + 1);
    if (num_text == NULL) {
        return ERR_NO_MEM;
    }
    str_copy(num_text, text, 0, -1);
    str_trim(num_text);
    int len = str_len(num_text);
    int is_neg = 0;
    int in_deci = 0;
    double deci_part = 0;
    int has_digit = 0;
    *p_value = 0;
    if (len == 0) {
        free(num_text);
        num_text = NULL;
        return ERR_INVALID_ARG;
    }
    for (int i = 0; i < len; i++) {
        if (i == 0 && num_text[i] == '-') {
            is_neg = 1;
            continue;
        }
        if (num_text[i] >= '0' && num_text[i] <= '9') {
            has_digit = 1;
            if (!in_deci) {
                *p_value = *p_value * 10 + num_text[i] - '0';
            } else {
                *p_value += (num_text[i] - '0') * deci_part;
                deci_part /= 10;
            }
        } else if (in_deci == 0 && num_text[i] == '.') {
            deci_part = 0.1;
            in_deci = 1;
        } else {
            free(num_text);
            num_text = NULL;
            return ERR_INVALID_ARG;
        }
    }
    if (num_text != NULL) {
        free(num_text);
        num_text = NULL;
    }
    if (!has_digit) {
        return ERR_INVALID_ARG;
    }
    if (is_neg) {
        *p_value = -*p_value;
    }
    if (*p_value > WMS_NUM_HIGH_LIMIT(int) || *p_value < WMS_NUM_LOW_LIMIT(int)) {
        return ERR_OVERFLOW;
    }
    return ERR_OK;
}

/**
 * @brief  判断文本能否解析为合法整数。
 * @param[in]  text  待判断文本
 * @return  1 是合法整数；0 不是（含 text 为 NULL 的情况）
 */
int num_is_int(const char *text)
{
    int temp;
    if (num_parse_int(text, &temp) == ERR_OK) {
        return 1;
    } else {
        return 0;
    }
}

/**
 * @brief  判断文本能否解析为合法浮点数。
 * @param[in]  text  待判断文本
 * @return  1 是合法浮点数；0 不是（含 text 为 NULL 的情况）
 */
int num_is_double(const char *text)
{
    double temp;
    if (num_parse_double(text, &temp) == ERR_OK) {
        return 1;
    } else {
        return 0;
    }
}

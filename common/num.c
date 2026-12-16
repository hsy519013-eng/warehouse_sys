/**
 * @file    num.c
 * @brief   数值解析与格式化的实现。标识符命名要求见 num.h 顶部注释块。
 * @author  [姓名]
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

/* TODO([姓名], 2026-12-04): 按 num.h 登记的清单实现函数体。
 *   内部一律 strtol / strtoll 并检查 endptr，不得用 atoi（规范（七）禁用清单）；
 *   解析失败的出参先置默认值（表 10-6「出参先置默认」）。 */


int num_min_int(int left, int right)
{
    return left < right ? left : right;
}

int num_max_int(int left, int right)
{
    return left > right ? left : right;
}

double num_min_double(double left, double right)
{
    return left < right ? left : right;
}

double num_max_double(double left, double right)
{
    return left > right ? left : right;
}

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

int num_len(int num)
{
    int len = 0;
    while (num) {
        len++;
        num /= 10;
    }
    return len;
}

int num_parse_int(const char *text, int *p_value)
{
    if (text == NULL) {
        return ERR_NULL_PTR;
    }
    char *num_text = (char*)malloc(sizeof(char) * str_len(text) + 1);
    str_copy(num_text, text, 0, -1);
    str_trim(num_text);
    int len = str_len(num_text);
    int is_neg = 0;
    *p_value = 0;
    for (int i = 0; i < len; i++) {
        if (i == 0 && num_text[i] == '-') {
            is_neg = 1;
            continue;
        }
        if (num_text[i] >= '0' && num_text[i] <= '9') {
            *p_value += *p_value * 10 + num_text[i] - '0';
        } else {
            return ERR_INVALID_ARG;
        }
    }
    if (is_neg) {
        *p_value = -*p_value;
    }
    if (*p_value > WMS_NUM_HIGH_LIMIT && *p_value > WMS_NUM_LOW_LIMIT) {
        return ERR_OVERFLOW;
    }
    return ERR_OK;
}

int num_parse_double(const char *text, double *p_value)
{
    if (text == NULL) {
        return ERR_NULL_PTR;
    }
    char *num_text = (char*)malloc(sizeof(char) * str_len(text) + 1);
    str_copy(num_text, text, 0, -1);
    str_trim(num_text);
    int len = str_len(num_text);
    int is_neg = 0;
    int in_deci = 0;
    double deci_part = 0;
    *p_value = 0;
    for (int i = 0; i < len; i++) {
        if (i == 0 && num_text[i] == '-') {
            is_neg = 1;
            continue;
        }
        if (num_text[i] >= '0' && num_text[i] <= '9') {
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
            return ERR_INVALID_ARG;
        }
    }
    if (is_neg) {
        *p_value = -*p_value;
    }
    if (*p_value > WMS_NUM_HIGH_LIMIT && *p_value > WMS_NUM_LOW_LIMIT) {
        return ERR_OVERFLOW;
    }
    return ERR_OK;
}

int num_format(int value, char *text, int limit, const char *mask)
{
    if (text == NULL) {
        return ERR_NULL_PTR;
    }
    if (limit < 0) {
        return ERR_INVALID_ARG;
    } else if (limit == 0) {
        *text = '\0';
        return ERR_OK;
    }
    char *buf = (char*)malloc(sizeof(char) * (num_len(value) + 1));
    for (int i = num_len(value) - 1; i >= 0; i--) {
        buf[i] = value % 10 - '0';
        value /= 10;
    }
    buf[num_len(value)] = '\0';
    str_copy(text, buf, 0, num_min_int(num_len(value) - 1, limit - 1));
    if (mask == NULL) {
        return ERR_OK;
    } else {
        int mask_len = str_len(mask);
        if (limit < mask_len) {
            return ERR_BUF_SMALL;
        }
        str_copy(text + (str_len(text) - mask_len), mask, 0, str_len(mask) - 1);
        return ERR_OK;
    }
    // return ERR_OK;
}
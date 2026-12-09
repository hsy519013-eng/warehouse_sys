/**
 * @file    num.c
 * @brief   数值解析与格式化的实现。标识符命名要求见 num.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "num.h"
#include <stddef.h>
#include "error_code.h"
#include "str.h"
#include "config.h"

/* TODO([姓名], 2026-12-04): 按 num.h 登记的清单实现函数体。
 *   内部一律 strtol / strtoll 并检查 endptr，不得用 atoi（规范（七）禁用清单）；
 *   解析失败的出参先置默认值（表 10-6「出参先置默认」）。 */

int num_parse_int(const char *text, int *p_value)
{
    if (text == NULL) {
        return ERR_NULL_PTR;
    }
    str_trim(text);
    int len = str_len(text);
    int is_neg = 0;
    *p_value = 0;
    for (int i = 0; i < len; i++) {
        if (i == 0 && text[i] == '-') {
            is_neg = 1;
            continue;
        }
        if (text[i] >= '0' && text[i] <= '9') {
            *p_value += *p_value * 10 + text[i] - '0';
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
    str_trim(text);
    int len = str_len(text);
    int is_neg = 0;
    int in_deci = 0;
    double deci_part = 0;
    *p_value = 0;
    for (int i = 0; i < len; i++) {
        if (i == 0 && text[i] == '-') {
            is_neg = 1;
            continue;
        }
        if (text[i] >= '0' && text[i] <= '9') {
            if (!in_deci) {
                *p_value = *p_value * 10 + text[i] - '0';
            } else {
                *p_value += (text[i] - '0') * deci_part;
                deci_part /= 10;
            }
        } else if (in_deci == 0 && text[i] == '.') {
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
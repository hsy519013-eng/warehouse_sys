/**
 * @file    str.c
 * @brief   字符串工具的实现。标识符命名要求见 str.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-06
 * @version 1.0.0
 */

#include "str.h"
#include <stdio.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdlib.h>
#include "error_code.h"
#include "config.h"

/* TODO([姓名], 2026-12-04): 按 str.h 登记的清单实现函数体。
 *   文件私有的辅助函数与变量一律 s_ 前缀（表 10-3 静态行）；
 *   读一行只用 fgets，不得出现 gets / strcpy / strcat / sprintf（规范（七））。 */

int str_len(const char *str)
{
    if (str == NULL) {
        return ERR_NULL_PTR;
    }
    int len_cnt = 0;
    for (; *str != '\0'; str++) {
        len_cnt++;
    }
    return len_cnt;
}

int str_copy(char *dest, const char *src, int start, int end)
{
    if (dest == NULL && src == NULL) {
        return ERR_NULL_PTR;
    }
    if (str_len(src) == 0) {
        *dest = '\0';
        return ERR_OK;
    }
    if (end >= 0 && end < start || end < 0 && str_len(src) + end < start) {
        return ERR_INVALID_ARG;
    }
    const char *src_start_temp = src + start;
    const char *src_end_temp = end < 0 ? src + str_len(src) + end : src + end;
    const char *p_src_temp = src_start_temp;
    char *p_dest_temp = dest;
    while(p_src_temp != src_end_temp) {
        *p_dest_temp++ = *p_src_temp++;
    }
    *p_dest_temp++ = *src_end_temp;
    *p_dest_temp = '\0';
    return ERR_OK;
}

int str_repeat(char *text, const char *raw, int times)
{
    if (text == NULL || raw == NULL) {
        return ERR_NULL_PTR;
    }
    if (times <= 0) {
        return ERR_INVALID_ARG;
    }
    char *repeated_text = (char*)malloc(sizeof(char) * times * str_len(raw) + 1);
    for (int i = 0; i < times; i++) {
        str_copy(repeated_text + i * str_len(raw), raw, 0, -1);
    }
    str_copy(text, repeated_text, 0, -1);
    return ERR_OK;
}

int str_trim(char *raw)
{
    if (raw == NULL) {
        return ERR_NULL_PTR;
    }
    int start = -1;
    int end = 0;
    for (int i = 0; i < str_len(raw); i++) {
        if (start == -1 && raw[i] != ' ' && raw[i] != '\n' && raw[i] != '\r') {
            start = i;
        }
        if (raw[i] != ' ' && raw[i] != '\n' && raw[i] != '\r') {
            end = i;
        }
    }
    if (start == -1) {
        *raw = '\0';
    } else {
        char *raw_temp = (char *)malloc((str_len(raw) + 1) * sizeof(char));
        str_copy(raw_temp, raw, 0, -1);
        str_copy(raw, raw_temp, start, end);
    }
    return ERR_OK;
}

int str_cmp(const char *left, const char *right)
{
    for (; *left != '\0' && *right != '\0'; left++, right++) {
        if (*left - *right != 0) {
            return *left > *right ? 1 : -1;
        } else {
            continue;
        }
    }
    if (*left == '\0' && *right == '\0') {
        return 0;
    } else if (*left == '\0') {
        return -1;
    } else {
        return 1;
    }
}

int str_find(const char *haystack, const char *needle)
{
    if (haystack == NULL || needle == NULL) {
        return ERR_NULL_PTR;
    }
    const char *p_start = haystack;
    for (; *p_start != '\0'; p_start++) {
        if (*p_start == *needle) {
            const char *p_haystack_temp = p_start;
            const char *p_needle_temp = needle;
            int is_equal = 1;
            for (; ; p_haystack_temp++, p_needle_temp++) {
                if (*p_needle_temp == '\0') {
                    break;
                } else if ((*p_haystack_temp == '\0' && *p_needle_temp != '\0') || *p_haystack_temp != *p_needle_temp) {
                    is_equal = 0;
                    break;
                }
            }
            if (is_equal) {
                return p_start - haystack;
            }
        }
    }
    return -1;
}

int str_count(const char *haystack, const char *needle)
{
    if (haystack == NULL || needle == NULL) {
        return ERR_NULL_PTR;
    }
    int count = 0;
    int now_ind = 0;
    while(1) {
        int next_ind = str_find(haystack + now_ind, needle);
        if (now_ind >= 0) {
            count++;
            now_ind += next_ind;
        } else {
            break;
        }
    }
    return count;
}

int str_format(char *dest, int cap, const char *fstr, ...)
{
    if (dest == NULL) {
        return ERR_NULL_PTR;
    }
    va_list args;
    va_start(args, fstr);
    int rc = vsnprintf(dest, cap, fstr, args);
    va_end(args);
    if (rc < 0) {
        return ERR_INVALID_ARG;
    } else if (rc >= cap) {
        return ERR_BUF_SMALL;
    } else {
        return ERR_OK;
    }
}

int str_load(char *input, int size, const char *prompt)
{
    if (input == NULL) {
        return ERR_NULL_PTR;
    }
    if (size < WMS_NUM_LOW_LIMIT(int) || size > WMS_NUM_HIGH_LIMIT(int)) {
        return ERR_OVERFLOW;
    } else if (size <= 0) {
        return ERR_BUF_SMALL;
    }
    printf("%s", prompt);
    if (fgets(input, size, stdin) == NULL) {
        return ERR_IO;
    }
    int len = str_len(input);
    if (len > 0 && input[len - 1] == '\n' || input[len - 1] == '\r') {
        input[--len] = '\0';
    } else if (!feof(stdin)) {
        while (1) {
            char ch = getchar();
            if (ch == '\n' || ch == '\r' || feof(stdin)) {
                break;
            }
        }
        return ERR_BUF_SMALL;
    }
    return ERR_OK;
}

int str_reverse(char *dest, const char *src)
{
    if (dest == NULL || src == NULL) {
        return ERR_NULL_PTR;
    }
    char *src_temp = (char*)malloc(sizeof(char) * (str_len(src) + 1));
    int src_len = str_len(src);
    for (int i = 0; i < src_len; i++) {
        dest[i] = src_temp[src_len - i - 1];
    }
    dest[src_len] = '\0';
    return ERR_OK;
}

int str_mask(char *text, int limit, const char *mask)
{
    int text_len;
    int mask_len;
    int prefix_len = 0;
    if (text == NULL || mask == NULL) {
        return ERR_NULL_PTR;
    }
    text_len = str_len(text);
    mask_len = str_len(mask);
    if (mask_len == 0) {
        return ERR_INVALID_ARG;
    }
    if (text_len <= limit) {
        return ERR_OK;
    }
    if (text_len < mask_len || limit < mask_len) {
        return ERR_BUF_SMALL;
    }
    /* 按字符前进：GBK 首字节 0x81~0xFE 占 2 字节，其余占 1 字节 */
    while (prefix_len < text_len) {
        unsigned char ch = (unsigned char)text[prefix_len];
        int width = (ch >= 0x81 && ch <= 0xFE) ? 2 : 1;

        if (prefix_len + width > limit - mask_len) {
            break; // 再放一个完整字就超了，停在上一个边界
        }
        prefix_len += width;
    }
    str_copy(text + prefix_len, mask, 0, mask_len - 1);
    return ERR_OK;
}

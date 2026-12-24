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

/**
 * @brief  计算字符串的字节长度（不含结尾 '\0'）。
 * @param[in]  str  待测字符串，不可为 NULL
 * @return  字节长度；str 为 NULL 时返回 ERR_NULL_PTR
 */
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

/**
 * @brief  把 src 的 [start, end] 闭区间子串复制到 dest，并在末尾补 '\0'。
 * @param[out] dest   接收子串的缓冲，容量由调用方保证
 * @param[in]  src    源字符串
 * @param[in]  start  起始下标（0 起）
 * @param[in]  end    结束下标（含）；为负时从末尾倒数（-1 表示最后一个字符）
 * @return  ERR_OK 成功；ERR_NULL_PTR 指针入参为空；ERR_INVALID_ARG 区间非法
 * @note    不检查 dest 容量；src 为空串时直接把 dest 置为空串，且不校验 start/end。
 */
int str_copy(char *dest, const char *src, int start, int end)
{
    if (dest == NULL || src == NULL) {
        return ERR_NULL_PTR;
    }
    int len = str_len(src);
    if (len == 0) {
        *dest = '\0';
        return ERR_OK;
    }
    if (end < 0) end = len + end;
    if (start < 0 || end < 0 || start > end || end >= len)
        return ERR_INVALID_ARG;
    const char *src_start_temp = src + start;
    const char *src_end_temp = end < 0 ? src + len + end : src + end;
    const char *p_src_temp = src_start_temp;
    char *p_dest_temp = dest;
    while(p_src_temp != src_end_temp) {
        *p_dest_temp++ = *p_src_temp++;
    }
    *p_dest_temp++ = *src_end_temp;
    *p_dest_temp = '\0';
    return ERR_OK;
}

/**
 * @brief  把字符串 raw 重复 times 次后写入 text。
 * @param[out] text   接收重复结果的缓冲，容量由调用方保证
 * @param[in]  raw    要重复的字符串
 * @param[in]  times  重复次数，须大于 0
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_INVALID_ARG times 不为正；
 *          ERR_NO_MEM 临时缓冲分配失败
 */
int str_repeat(char *text, const char *raw, int times)
{
    if (text == NULL || raw == NULL) {
        return ERR_NULL_PTR;
    }
    if (times <= 0) {
        return ERR_INVALID_ARG;
    }
    char *repeated_text = (char*)malloc(sizeof(char) * times * str_len(raw) + 1);
    if (repeated_text == NULL) {
        return ERR_NO_MEM;
    }
    for (int i = 0; i < times; i++) {
        str_copy(repeated_text + i * str_len(raw), raw, 0, -1);
    }
    str_copy(text, repeated_text, 0, -1);
    free(repeated_text);
    repeated_text = NULL;
    return ERR_OK;
}

/**
 * @brief  原地去掉字符串首尾的空格、'\n'、'\r'。
 * @param[in,out] raw  待裁剪的字符串，内容被左移并补 '\0'
 * @return  ERR_OK 成功；ERR_NULL_PTR raw 为 NULL；ERR_NO_MEM 临时缓冲分配失败
 * @note    全空白字符串裁剪后变为空串。
 */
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
        if (raw_temp == NULL) {
            return ERR_NO_MEM;
        }
        str_copy(raw_temp, raw, 0, -1);
        str_copy(raw, raw_temp, start, end);
        free(raw_temp);
        raw_temp = NULL;
    }
    return ERR_OK;
}

/**
 * @brief  按字节序比较两个字符串。
 * @param[in]  left   左串
 * @param[in]  right  右串
 * @return  0 两串相等；1 left 大于 right；-1 left 小于 right
 * @note    逐字节比较，不处理 NULL 入参。
 */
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

/**
 * @brief  在 haystack 中查找子串 needle 首次出现的位置。
 * @param[in]  haystack  被查找的主串
 * @param[in]  needle    要查找的子串
 * @return  命中返回起始下标（0 起，字节偏移）；未找到返回 -1；
 *          任一参数为 NULL 返回 ERR_NULL_PTR
 */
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

/**
 * @brief  统计子串 needle 在 haystack 中出现的次数。
 * @param[in]  haystack  主串
 * @param[in]  needle    要统计的子串
 * @return  出现次数；任一参数为 NULL 返回 ERR_NULL_PTR
 * @note    按匹配起点逐字节后移，允许重叠计数（"aaa" 中 "aa" 计 2 次）；
 *          needle 为空串时返回 0。
 */
int str_count(const char *haystack, const char *needle)
{
    if (haystack == NULL || needle == NULL) {
        return ERR_NULL_PTR;
    }
    int count = 0;
    int now_ind = 0;
    while(1) {
        int next_ind = str_find(haystack + now_ind, needle);
        if (next_ind >= 0) {
            count++;
            now_ind += next_ind + 1;
        } else {
            break;
        }
    }
    return count;
}

/**
 * @brief  按 printf 风格格式把可变参数写入 dest。
 * @param[out] dest   接收格式化结果的缓冲
 * @param[in]  cap    dest 的容量（字节，含结尾 '\0'）
 * @param[in]  fstr   格式串
 * @param[in]  ...    与格式串匹配的可变参数
 * @return  ERR_OK 成功；ERR_NULL_PTR dest 为 NULL；ERR_INVALID_ARG 格式化失败；
 *          ERR_BUF_SMALL 结果超过 cap
 * @note    内部走 vsnprintf；截断时 dest 仍以 '\0' 收尾。
 */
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

/**
 * @brief  打印提示语并从标准输入读取一行文本（去掉行尾换行）。
 * @param[out] input   接收输入内容的缓冲
 * @param[in]  size    input 的容量（字节）
 * @param[in]  prompt  提示语，不可为 NULL
 * @return  ERR_OK 读取成功；ERR_NULL_PTR input 为 NULL；
 *          ERR_OVERFLOW size 超出允许范围；ERR_BUF_SMALL size 过小或输入行超长；
 *          ERR_IO 读取失败
 * @note    输入行超长时丢弃该行剩余字符再返回 ERR_BUF_SMALL，避免残留污染下一次读取。
 */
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
    if (len > 0 && (input[len - 1] == '\n' || input[len - 1] == '\r')) {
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

/**
 * @brief  把 src 逆序复制到 dest。
 * @param[out] dest  接收逆序结果的缓冲，容量至少为 str_len(src) + 1
 * @param[in]  src   源字符串
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_NO_MEM 临时缓冲分配失败
 */
int str_reverse(char *dest, const char *src)
{
    if (dest == NULL || src == NULL) {
        return ERR_NULL_PTR;
    }
    char *src_temp = (char*)malloc(sizeof(char) * (str_len(src) + 1));
    if (src_temp == NULL) {
        return ERR_NO_MEM;
    }
    int src_len = str_len(src);
    str_copy(src_temp, src, 0, -1);
    for (int i = 0; i < src_len; i++) {
        dest[i] = src_temp[src_len - i - 1];
    }
    dest[src_len] = '\0';
    free(src_temp);
    src_temp = NULL;
    return ERR_OK;
}

/**
 * @brief  文本超过 limit 时在字符边界处截断，并在末尾覆写掩码 mask。
 * @param[in,out] text   待截断字符串，原地修改
 * @param[in]     limit  结果允许的最大字节数
 * @param[in]     mask   末尾掩码，如 "..."
 * @return  ERR_OK 未超长或截断成功；ERR_NULL_PTR 参数为空；
 *          ERR_INVALID_ARG mask 为空串；ERR_BUF_SMALL 需要截断但 limit 小于掩码长度
 * @note    按 GBK 字符宽度（首字节 0x81~0xFE 占 2 字节）寻找边界，
 *          保证掩码不会落到汉字的第二字节上。
 */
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
    while (prefix_len < text_len) {
        unsigned char ch = (unsigned char)text[prefix_len];
        int width = (ch >= 0x81 && ch <= 0xFE) ? 2 : 1;

        if (prefix_len + width > limit - mask_len) {
            break;
        }
        prefix_len += width;
    }
    str_copy(text + prefix_len, mask, 0, mask_len - 1);
    return ERR_OK;
}

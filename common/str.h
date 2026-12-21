/**
 * @file    str.h
 * @brief   字符串工具：裁剪、查找、格式化。公共层，不依赖任何业务模块。
 * @author  黄硕
 * @date    2026-12-06
 * @version 1.0.0
 * @note    str_trim 是规范（七）正文直接指定的固定名，虽 trim 不在表 10-3 的动词
 *          白名单内，仍照用；已登记在 README「规范内部不一致」一节。同族新增函数
 *          不得再自行扩展白名单外动词。
 */

#ifndef WMS_STR_H
#define WMS_STR_H

#include <stddef.h>

int str_len(const char *str);
int str_copy(char *dest, const char *src, int start, int end);
int str_reverse(char *dest, const char *src);
int str_repeat(char *text, const char *raw, int times);
int str_trim(char *raw);
int str_cmp(const char *left, const char *right);
int str_find(const char *haystack, const char *needle);
int str_count(const char *haystack, const char *needle);
int str_format(char *dest, int cap, const char *fstr, ...);
int str_load(char *input, int size, const char *prompt);
int str_mask(char *text, int limit, const char *mask);

#endif /* WMS_STR_H */

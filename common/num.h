/**
 * @file    num.h
 * @brief   数值解析与格式化。公共层，替代 atoi / atof 的唯一入口。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    num_parse_long 是规范（七）正文直接指定的固定名。任何用户输入转数值
 *          都必须经本模块，业务代码里不得出现 atoi（规范（七）禁用函数清单，发现即退回）。
 */

#ifndef WMS_NUM_H
#define WMS_NUM_H

#include <stddef.h>

/*
 * 命名约定（表 10-3 函数行）
 *   前缀 num_ + 白名单动词 + 名词
 *   注意：num 作为模块前缀时不算缩写违规（naming-rules 第四节允许）；
 *         但函数内部的局部变量不得再用 num 表示"数量"，数量写 item_count。
 *
 * 待登记函数
 *   num_parse_long  解析长整数，内部 strtol 并检查 endptr，非法输入返回错误码
 *   num_parse_int   解析整数，同上
 *   num_format      数值转显示文本，可带千分位
 *   金额一律按「分」传递（int），不得用浮点累加（规范（四）注释示例）
 */

int num_min_int(int left, int right);
int num_max_int(int left, int right);
double num_min_double(double left, double right);
double num_max_double(double left, double right);
int num_cmp_double(double left, double right, double eps);
int num_len(int num);
int num_parse_int(const char *text, int *p_value);
int num_parse_double(const char *text, double *p_value);
int num_is_int(const char *text);
int num_is_double(const char *text);

#endif /* WMS_NUM_H */

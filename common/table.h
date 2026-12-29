/**
 * @file    table.h
 * @brief   控制台表格输出：表头、数据行、分隔线、列宽计算。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    规范（七）规定：输出对齐一律交给本模块，业务代码里禁止手写空格拼对齐，
 *          否则改列宽要改几十处。每列显示宽度由调用方经 table_width 传入（业务代码常用
 *          8 或 20，不得超过 WMS_TABLE_WIDTH=32）；分隔线长度为 (table_width+1)×列数，
 *          当前未把总宽度限制在 78 列以内。
 */

#ifndef WMS_TABLE_H
#define WMS_TABLE_H

#include <stddef.h>
#include "types.h"

int table_parse_head(Table *table, const char *raw);
int table_parse_row(Table *table, const char *raw);
int table_parse_update_row(Table *table, const char *raw, int row);
int table_print_header(const Table *table, int table_width);
int table_print_row(const Table *table, int row, int table_width);
int table_print_splitline(const Table *table, int table_width);
int table_print_all(const Table *table, int table_width);
int table_print_all_by_keywords(const Table *table, const char *keywords, int table_width);
int table_print_cols(const Table *table, int table_width, ...);
int table_print_cols_with_index(const Table *table, int table_width, ...);

#endif /* WMS_TABLE_H */

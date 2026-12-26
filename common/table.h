/**
 * @file    table.h
 * @brief   控制台表格输出：表头、数据行、分隔线、列宽计算。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    规范（七）规定：输出对齐一律交给本模块，业务代码里禁止手写空格拼对齐，
 *          否则改列宽要改几十处。列宽上限 80 列，因为要留在 78 列控制台里（总则 4）。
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
int table_get_column_by_name(const Table *table, const char *column_name, int column_list[], int *rows);
int table_get_column_by_index(const Table *table, int column_ind, int column_list[], int *rows);

#endif /* WMS_TABLE_H */

/**
 * @file    table.c
 * @brief   控制台表格输出的实现。标识符命名要求见 table.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "table.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "error_code.h"
#include "str.h"

/* TODO([姓名], 2026-12-04): 按 table.h 登记的清单实现函数体。
 *   单行输出不超过 80 列（总则 4）；中文列宽按显示宽度而非字节数计算；
 *   不使用 ANSI 颜色转义，强调靠【警告】这类文字前缀（规范（七））。 */

int table_parse_head(Table *table, const char *raw)
{
    if (table == NULL || raw == NULL) {
        return ERR_NULL_PTR;
    }
    table->column = 0;
    table->data_row = 0;
    int find_start = 0;
    while(1) {
        int comma_ind = str_find(raw + find_start, ",");
        if (comma_ind >= 0) {
            str_copy(table->th[table->column++], raw, find_start, find_start + comma_ind - 1);
            find_start += comma_ind + 1;
        } else {
            comma_ind = str_find(raw + find_start, "\n");
            if (comma_ind >= 0) {
                str_copy(table->th[table->column++], raw, find_start, find_start + comma_ind - 1);
                break;
            } else {
                return ERR_BUF_SMALL;
            }
        }
    }
    return ERR_OK;
}

int table_parse_row(Table *table, const char *raw)
{
    if (table == NULL || raw == NULL) {
        return ERR_NULL_PTR;
    }
    int find_start = 0;
    for (int i = 0; i < table->column; i++) {
        int comma_ind = str_find(raw + find_start, ",");
        if (comma_ind < 0) {
            comma_ind = str_find(raw + find_start, "\n");
            if (comma_ind < 0) {
                str_copy(table->td[table->data_row][i], "", 0, -1);
                continue;
            }
        }
        str_copy(table->td[table->data_row][i], raw, find_start, find_start + comma_ind - 1);
        find_start += comma_ind + 1;
    }
    table->data_row++;
    return ERR_OK;
}

int table_parse_update_row(Table *table, const char *raw, int row)
{
    if (table == NULL || raw == NULL) {
        return ERR_NULL_PTR;
    }
    int find_start = 0;
    for (int i = 0; i < table->column; i++) {
        int comma_ind = str_find(raw + find_start, ",");
        if (comma_ind < 0) {
            comma_ind = str_find(raw + find_start, "\n");
            if (comma_ind < 0) {
                str_copy(table->td[row][i], "", 0, -1);
                continue;
            }
        }
        str_copy(table->td[row][i], raw, find_start, find_start + comma_ind - 1);
        find_start += comma_ind + 1;
    }
    return ERR_OK;
}

int table_print_header(const Table *table)
{
    for (int i = 0; i < table->column; i++) {
        char *head_temp = (char*)malloc(sizeof(char) * str_len(table->th[i]));
        str_copy(head_temp, table->th[i], 0, -1);
        str_mask(head_temp, WMS_TABLE_WIDTH, "...");
        printf("%-"WMS_TABLE_WIDTH_FORMAT"s|", head_temp);
    }
    printf("\n");
    return ERR_OK;
}

int table_print_row(const Table *table, int row)
{
    for (int i = 0; i < table->column; i++) {
        char *data_temp = (char*)malloc(sizeof(char) * str_len(table->td[row][i]));
        str_copy(data_temp, table->td[row][i], 0, -1);
        str_mask(data_temp, WMS_TABLE_WIDTH, "...");
        printf("%-"WMS_TABLE_WIDTH_FORMAT"s|", data_temp);
    }
    printf("\n");
    return ERR_OK;
}

int table_print_splitline(const Table *table)
{
    char *splitline = (char*)malloc(sizeof(char) * table->column * (WMS_TABLE_WIDTH + 1) + 1);
    str_repeat(splitline, "-", (WMS_TABLE_WIDTH + 1) * table->column);
    printf("%s\n", splitline);
    return ERR_OK;
}

int table_print_all(const Table *table)
{
    table_print_splitline(table);
    table_print_header(table);
    table_print_splitline(table);
    for (int i = 0; i < table->data_row; i++) {
        table_print_row(table, i);
    }
    table_print_splitline(table);
    return ERR_OK;
}

int table_print_all_by_keywords(const Table *table, const char *keywords)
{
    table_print_splitline(table);
    table_print_header(table);
    table_print_splitline(table);
    for (int i = 0; i < table->data_row; i++) {
        int is_sub = 0;
        for (int j = 0; j < table->column; j++) {
            if (str_find(table->td[i][j], keywords) >= 0) {
                is_sub = 1;
                break;
            }
        }
        if (is_sub) {
            table_print_row(table, i);
        }
    }
    table_print_splitline(table);
    return ERR_OK;
}

int table_get_column_by_name(const Table *table, const char *column_name, int column_list[], int *rows)
{

}

int table_get_column_by_index(const Table *table, int column_ind, int column_list[], int *rows)
{

}

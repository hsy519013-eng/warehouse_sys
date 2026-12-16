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

int table_get_column_by_name(const Table *table, const char *column_name, int column_list[], int *rows)
{

}

int table_get_column_by_index(const Table *table, int column_ind, int column_list[], int *rows)
{

}

/**
 * @file    table.c
 * @brief   控制台表格输出的实现。标识符命名要求见 table.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "table.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "error_code.h"
#include "str.h"

#define CHECK_MEM_ERR(func) if (func == ERR_NO_MEM) { return ERR_NO_MEM; }

/**
 * @brief  解析 CSV 表头行，按逗号切分写入 table->th[] 并确定列数。
 * @param[out] table  接收表头的表对象，进入时清零 column 与 data_row
 * @param[in]  raw    表头行文本，须以 '\n' 结尾
 * @return  ERR_OK 解析成功；ERR_NULL_PTR 参数为空；ERR_BUF_SMALL 找不到行尾 '\n'
 * @note    列数由逗号分隔出的字段数决定，不校验是否超过 WMS_TABLE_CAP。
 */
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

/**
 * @brief  解析一行 CSV 数据，按当前列数写入 table->td[data_row] 并把 data_row 加一。
 * @param[in,out] table  目标表，列数由 table_parse_head 预先确定
 * @param[in]     raw    数据行文本
 * @return  ERR_OK 解析成功；ERR_NULL_PTR 参数为空
 * @note    找不到分隔符与行尾时对应列填空串；不检查 data_row 是否超过 WMS_MAX_LINES。
 */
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

/**
 * @brief  解析一行 CSV 数据，覆盖写入 table->td[row] 的各个列（更新指定行）。
 * @param[in,out] table  目标表，列数由表头确定
 * @param[in]     raw    数据行文本
 * @param[in]     row    要覆盖的数据行下标（0 起）
 * @return  ERR_OK 解析成功；ERR_NULL_PTR 参数为空
 * @note    不改变 data_row，行下标是否合法由调用方保证。
 */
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

/**
 * @brief  按固定列宽打印表头一行，各列用 '|' 分隔。
 * @param[in]  table      待打印表头的表
 * @param[in]  table_width  每列显示宽度（字符数）
 * @return  ERR_OK 已打印；ERR_NO_MEM 临时缓冲分配失败
 * @note    超过 table_width 的列用 "..." 掩码截断，输出到标准输出。
 */
int table_print_header(const Table *table, int table_width)
{
    char *head_temp = (char*)malloc(sizeof(char) * WMS_TABLE_WIDTH + 1);
    if (head_temp == NULL) {
        return ERR_NO_MEM;
    }
    for (int i = 0; i < table->column; i++) {
        str_copy(head_temp, table->th[i], 0, -1);
        str_mask(head_temp, table_width, "...");
        char format_str[16];
        str_format(format_str, sizeof(format_str), "%%-%ds|", table_width);
        printf(format_str, head_temp);
    }
    printf("\n");
    free(head_temp);
    head_temp = NULL;
    return ERR_OK;
}

/**
 * @brief  按固定列宽打印指定数据行，各列用 '|' 分隔。
 * @param[in]  table      目标表
 * @param[in]  row        数据行下标（0 起）
 * @param[in]  table_width  每列显示宽度（字符数）
 * @return  ERR_OK 已打印；ERR_NO_MEM 临时缓冲分配失败
 * @note    超过 table_width 的列用 "..." 掩码截断，输出到标准输出。
 */
int table_print_row(const Table *table, int row, int table_width)
{
    char *data_temp = (char*)malloc(sizeof(char) * WMS_TABLE_WIDTH + 1);
    if (data_temp == NULL) {
        return ERR_NO_MEM;
    }
    for (int i = 0; i < table->column; i++) {
        str_copy(data_temp, table->td[row][i], 0, -1);
        str_mask(data_temp, table_width, "...");
        char format_str[16];
        str_format(format_str, sizeof(format_str), "%%-%ds|", table_width);
        printf(format_str, data_temp);
    }
    printf("\n");
    free(data_temp);
    data_temp = NULL;
    return ERR_OK;
}

/**
 * @brief  打印一条与表格等宽的 '-' 分隔线。
 * @param[in]  table      用于计算列数的表
 * @param[in]  table_width  每列显示宽度（字符数）
 * @return  ERR_OK 已打印；ERR_NO_MEM 临时缓冲分配失败
 * @note    分隔线长度按 (table_width + 1) * 列数 计算。
 */
int table_print_splitline(const Table *table, int table_width)
{
    char *splitline = (char*)malloc(sizeof(char) * table->column * (WMS_TABLE_WIDTH + 1) + 1);
    if (splitline == NULL) {
        return ERR_NO_MEM;
    }
    str_repeat(splitline, "-", (table_width + 1) * table->column);
    printf("%s\n", splitline);
    free(splitline);
    splitline = NULL;
    return ERR_OK;
}

/**
 * @brief  打印整张表：分隔线、表头、分隔线、全部数据行、分隔线。
 * @param[in]  table      待打印的表
 * @param[in]  table_width  每列显示宽度（字符数）
 * @return  ERR_OK 已打印；ERR_NO_MEM 临时缓冲分配失败
 * @note    只负责显示，不做筛选或排序；任一子打印步骤分配失败即提前返回。
 */
int table_print_all(const Table *table, int table_width)
{
    CHECK_MEM_ERR(table_print_splitline(table, table_width));
    CHECK_MEM_ERR(table_print_header(table, table_width));
    CHECK_MEM_ERR(table_print_splitline(table, table_width));
    for (int i = 0; i < table->data_row; i++) {
        CHECK_MEM_ERR(table_print_row(table, i, table_width));
    }
    CHECK_MEM_ERR(table_print_splitline(table, table_width));
    return ERR_OK;
}

/**
 * @brief  按关键字筛选并打印表：只输出任意一列包含关键字的数据行。
 * @param[in]  table      待筛选打印的表
 * @param[in]  keywords   关键字子串，不可为 NULL
 * @param[in]  table_width  每列显示宽度（字符数）
 * @return  ERR_OK 已打印；ERR_NO_MEM 临时缓冲分配失败
 * @note    逐格用 str_find 做子串匹配，命中即输出该行；表头与分隔线照常打印；
 *          任一子打印步骤分配失败即提前返回。
 */
int table_print_all_by_keywords(const Table *table, const char *keywords, int table_width)
{
    CHECK_MEM_ERR(table_print_splitline(table, table_width));
    CHECK_MEM_ERR(table_print_header(table, table_width));
    CHECK_MEM_ERR(table_print_splitline(table, table_width));
    for (int i = 0; i < table->data_row; i++) {
        int is_sub = 0;
        for (int j = 0; j < table->column; j++) {
            if (str_find(table->td[i][j], keywords) >= 0) {
                is_sub = 1;
                break;
            }
        }
        if (is_sub) {
            CHECK_MEM_ERR(table_print_row(table, i, table_width));
        }
    }
    CHECK_MEM_ERR(table_print_splitline(table, table_width));
    return ERR_OK;
}

/**
 * @brief  打印表格中指定列的各列数据。
 * @param[in]  table      待打印的表
 * @param[in]  table_width  每列显示宽度（字符数）
 * @param[in]  ...        要打印的列下标（0 起，int 类型），以 -1 结束
 * @return  ERR_OK 已打印；ERR_NULL_PTR table 为空；ERR_INVALID_ARG 参数非法
 *          （table_width <= 0、未给出列、列下标越界或超过 WMS_TABLE_CAP）；ERR_NO_MEM 分配失败
 * @note    新建一张只含所选列的临时表，按列拷入表头与数据后交给 table_print_all 打印；
 *          用法示例：table_print_cols(table, 15, 0, 3, -1);
 */
int table_print_cols(const Table *table, int table_width, ...)
{
    if (table == NULL) {
        return ERR_NULL_PTR;
    }
    if (table_width <= 0) {
        return ERR_INVALID_ARG;
    }
    int cols[WMS_TABLE_CAP];
    int col_count = 0;
    va_list args;
    va_start(args, table_width);
    while (1) {
        int col = va_arg(args, int);
        if (col == -1) {
            break;
        }
        if (col < 0 || col >= table->column || col_count >= WMS_TABLE_CAP) {
            va_end(args);
            return ERR_INVALID_ARG;
        }
        cols[col_count++] = col;
    }
    va_end(args);
    if (col_count <= 0) {
        return ERR_INVALID_ARG;
    }
    Table *print_table = (Table*)malloc(sizeof(Table));
    if (print_table == NULL) {
        return ERR_NO_MEM;
    }
    print_table->column = col_count;
    print_table->data_row = table->data_row;
    for (int i = 0; i < col_count; i++) {
        str_copy(print_table->th[i], table->th[cols[i]], 0, -1);
    }
    for (int r = 0; r < table->data_row; r++) {
        for (int i = 0; i < col_count; i++) {
            str_copy(print_table->td[r][i], table->td[r][cols[i]], 0, -1);
        }
    }
    int rc = table_print_all(print_table, table_width);
    free(print_table);
    print_table = NULL;
    return rc;
}

/**
 * @brief  打印表格中指定列的各列数据，并在最前面加上从 1 开始的序号列。
 * @param[in]  table      待打印的表
 * @param[in]  table_width  每列显示宽度（字符数）
 * @param[in]  ...        要打印的列下标（0 起，int 类型），以 -1 结束
 * @return  ERR_OK 已打印；ERR_NULL_PTR table 为空；ERR_INVALID_ARG 参数非法
 *          （table_width <= 0、未给出列、列下标越界或列数超过 WMS_TABLE_CAP 容纳范围）；
 *          ERR_NO_MEM 分配失败
 * @note    新建一张临时表，第 0 列为序号列（表头 "序号"，数据从 1 递增），其余列按所选列
 *          拷入表头与数据，之后交给 table_print_all 打印；
 *          用法示例：table_print_cols_with_index(table, 15, 0, 3, -1);
 */
int table_print_cols_with_index(const Table *table, int table_width, ...)
{
    if (table == NULL) {
        return ERR_NULL_PTR;
    }
    if (table_width <= 0) {
        return ERR_INVALID_ARG;
    }
    int cols[WMS_TABLE_CAP];
    int col_count = 0;
    va_list args;
    va_start(args, table_width);
    while (1) {
        int col = va_arg(args, int);
        if (col == -1) {
            break;
        }
        if (col < 0 || col >= table->column || col_count >= WMS_TABLE_CAP) {
            va_end(args);
            return ERR_INVALID_ARG;
        }
        cols[col_count++] = col;
    }
    va_end(args);
    if (col_count <= 0 || col_count >= WMS_TABLE_CAP) {
        return ERR_INVALID_ARG;
    }
    int print_cols = col_count + 1;
    Table *print_table = (Table*)malloc(sizeof(Table));
    if (print_table == NULL) {
        return ERR_NO_MEM;
    }
    print_table->column = print_cols;
    print_table->data_row = table->data_row;
    str_copy(print_table->th[0], "序号", 0, -1);
    for (int i = 0; i < col_count; i++) {
        str_copy(print_table->th[i + 1], table->th[cols[i]], 0, -1);
    }
    for (int r = 0; r < table->data_row; r++) {
        char index_buf[16];
        str_format(index_buf, sizeof(index_buf), "%d", r + 1);
        str_copy(print_table->td[r][0], index_buf, 0, -1);
        for (int i = 0; i < col_count; i++) {
            str_copy(print_table->td[r][i + 1], table->td[r][cols[i]], 0, -1);
        }
    }
    int rc = table_print_all(print_table, table_width);
    free(print_table);
    print_table = NULL;
    return rc;
}

/**
 * @brief  按列名定位列，收集该列各数据行的行下标到 column_list 并统计行数。
 * @param[in]  table        目标表
 * @param[in]  column_name  列名，与 table->th[] 中的表头比对
 * @param[out] column_list  接收命中行下标的数组，由调用方分配
 * @param[out] rows         接收命中行数
 * @return  待实现；约定成功返回 ERR_OK，参数为空返回 ERR_NULL_PTR
 * @note    当前函数体为空，尚未实现，调用前需先补全。
 */
int table_get_column_by_name(const Table *table, const char *column_name, int column_list[], int *rows)
{

}

/**
 * @brief  按列下标定位列，收集该列各数据行的行下标到 column_list 并统计行数。
 * @param[in]  table        目标表
 * @param[in]  column_ind   列下标（0 起）
 * @param[out] column_list  接收命中行下标的数组，由调用方分配
 * @param[out] rows         接收命中行数
 * @return  待实现；约定成功返回 ERR_OK，参数为空返回 ERR_NULL_PTR
 * @note    当前函数体为空，尚未实现，调用前需先补全。
 */
int table_get_column_by_index(const Table *table, int column_ind, int column_list[], int *rows)
{

}

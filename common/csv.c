/**
 * @file    csv.c
 * @brief   CSV 读写的实现。标识符命名要求见 csv.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "csv.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "error_code.h"
#include "str.h"
#include "table.h"

/**
 * @brief  从 CSV 文件读入整张表：先解析表头，再逐行追加数据行。
 * @param[out] table     接收表头与数据行的表对象，由调用方提供存储
 * @param[in]  filename  CSV 文件路径，不可为 NULL
 * @return  ERR_OK 读取成功；ERR_IO 文件打开失败或表头行读取失败；
 *          其余为 table_parse_head 返回的解析错误码；
 *          ERR_LINES_EXCEED 数据行数超过 WMS_MAX_LINES
 * @note    文件句柄在所有返回路径上都会关闭；解析表头会先清空表内原有计数。
 */
int csv_load(Table *table, const char *filename)
{
    FILE *csvfile = fopen(filename, "r");
    if (csvfile == NULL) {
        return ERR_IO;
    }
    char head_line[WMS_INPUT_CAP];
    if (!fgets(head_line, WMS_INPUT_CAP, csvfile)) {
        return ERR_IO;
    }
    int rc = table_parse_head(table, head_line);
    if (rc != ERR_OK) {
        fclose(csvfile);
        return rc;
    }
    char row_line[WMS_INPUT_CAP];
    while (fgets(row_line, WMS_INPUT_CAP, csvfile)) {
        table_parse_row(table, row_line);
        if (feof(csvfile)) {
            break;
        } else if (table->data_row >= WMS_MAX_LINES) {
            fclose(csvfile);
            return ERR_LINES_EXCEED;
        }
    }
    fclose(csvfile);
    return ERR_OK;
}

/**
 * @brief  把整张表写到 CSV 文件：先输出表头，再逐行输出数据。
 * @param[in]  table     待写出的表，列数与行数须已正确设置
 * @param[in]  filename  CSV 文件路径
 * @return  ERR_OK 写出成功；ERR_IO 文件打开失败
 * @note    以 "w" 模式覆盖写入，列间用逗号分隔、行尾写 '\n'。
 */
int csv_save(Table *table, const char *filename)
{
    FILE *csvfile = fopen(filename, "w");
    if (csvfile == NULL) {
        return ERR_IO;
    }
    for (int i = 0; i < table->column; i++) {
        if (i != 0) {
            fwrite(",", sizeof(char), 1, csvfile);
        }
        fwrite(table->th[i], sizeof(char), str_len(table->th[i]), csvfile);
    }
    fwrite("\n", sizeof(char), 1, csvfile);
    for (int i = 0; i < table->data_row; i++) {
        for (int j = 0; j < table->column; j++) {
            if (j != 0) {
                fwrite(",", sizeof(char), 1, csvfile);
            }
            fwrite(table->td[i][j], sizeof(char), str_len(table->td[i][j]), csvfile);
        }
        fwrite("\n", sizeof(char), 1, csvfile);
    }
    fclose(csvfile);
    return ERR_OK;
}

/**
 * @brief  把整张表写到 CSV 文件，并跳过指定数据行（用于删除该行）。
 * @param[in]  table       待写出的表
 * @param[in]  filename    CSV 文件路径
 * @param[in]  remove_row  要跳过的数据行下标（0 起）；越界时不跳过任何行
 * @return  ERR_OK 写出成功；ERR_IO 文件打开失败
 * @note    输出格式与 csv_save 相同，只少写 remove_row 对应的那一行。
 */
int csv_save_remove(Table *table, const char *filename, int remove_row)
{
    FILE *csvfile = fopen(filename, "w");
    if (csvfile == NULL) {
        return ERR_IO;
    }
    for (int i = 0; i < table->column; i++) {
        if (i != 0) {
            fwrite(",", sizeof(char), 1, csvfile);
        }
        fwrite(table->th[i], sizeof(char), str_len(table->th[i]), csvfile);
    }
    fwrite("\n", sizeof(char), 1, csvfile);
    for (int i = 0; i < table->data_row; i++) {
        if (i == remove_row) {
            continue;
        }
        for (int j = 0; j < table->column; j++) {
            if (j != 0) {
                fwrite(",", sizeof(char), 1, csvfile);
            }
            fwrite(table->td[i][j], sizeof(char), str_len(table->td[i][j]), csvfile);
        }
        fwrite("\n", sizeof(char), 1, csvfile);
    }
    fclose(csvfile);
    return ERR_OK;
}

/**
 * @brief  释放表句柄指向的堆内存，并把调用方的句柄置为 NULL。
 * @param[in,out] pp_table  表句柄的地址，不可为 NULL
 * @return  ERR_OK 释放完成或句柄原本为 NULL；ERR_NULL_PTR pp_table 为 NULL
 * @note    重复调用安全；表对象必须是在堆上分配的，否则不得调用本函数。
 */
int csv_free(Table **pp_table)
{
    if (pp_table == NULL) {
        return ERR_NULL_PTR;
    }
    if (*pp_table == NULL) {
        return ERR_OK;
    }
    free(*pp_table);
    *pp_table = NULL;
    return ERR_OK;
}

/**
 * @file    csv.c
 * @brief   CSV 读写的实现。标识符命名要求见 csv.h 顶部注释块。
 * @author  [姓名]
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

/* TODO([姓名], 2026-12-04): 按 csv.h 登记的清单实现函数体。
 *   每个 fopen 必须有配对的 fclose，提前 return 的分支用 goto cleanup 收尾
 *   （表 10-6「资源单一出口」）；csv_load 成功必须配对 csv_free。 */

int csv_load(Table *table, const char *filename)
{
    FILE *csvfile = fopen(filename, "r");
    if (csvfile == NULL) {
        return ERR_IO;
    }
    // 读标题行
    char head_line[WMS_INPUT_CAP];
    if (!fgets(head_line, WMS_INPUT_CAP, csvfile)) {
        return ERR_IO; // 如果第一行都读取失败，或者没有第一行则返回报错
    }
    int rc = table_parse_head(table, head_line);
    if (rc != ERR_OK) {
        fclose(csvfile);
        return rc;
    }
    // 读各行
    char row_line[WMS_INPUT_CAP];
    while (fgets(row_line, WMS_INPUT_CAP, csvfile)) {
        // 读到eof不进入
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

int csv_save(Table *table, const char *filename)
{
    FILE *csvfile = fopen(filename, "w");
    if (csvfile == NULL) {
        return ERR_IO;
    }
    // 写标题行
    for (int i = 0; i < table->column; i++) {
        if (i != 0) {
            fwrite(",", sizeof(char), 1, csvfile);
        }
        fwrite(table->th[i], sizeof(char), str_len(table->th[i]), csvfile);
    }
    fwrite("\n", sizeof(char), 1, csvfile);
    // 写各行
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

int csv_save_remove(Table *table, const char *filename, int remove_row)
{
    FILE *csvfile = fopen(filename, "w");
    if (csvfile == NULL) {
        return ERR_IO;
    }
    // 写标题行
    for (int i = 0; i < table->column; i++) {
        if (i != 0) {
            fwrite(",", sizeof(char), 1, csvfile);
        }
        fwrite(table->th[i], sizeof(char), str_len(table->th[i]), csvfile);
    }
    fwrite("\n", sizeof(char), 1, csvfile);
    // 写各行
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

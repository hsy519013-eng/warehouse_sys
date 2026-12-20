/**
 * @file    warehouse.c
 * @brief   仓库信息管理的实现。标识符命名要求见 warehouse.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "warehouse.h"

#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include "../common/csv.h"
#include "../common/error_msg.h"
#include "../common/log.h"
#include "../common/config.h"
#include "../common/table.h"
#include "../common/str.h"

/* TODO([姓名], 2026-12-04): 按 warehouse.h 登记的清单实现函数体。
 *   失败分支要么返回 ERR_* 码要么写日志，不允许"失败了却返回成功"（表 10-6）；
 *   文件私有的辅助函数与变量一律 s_ 前缀（表 10-3 静态行）；
 *   读写一律经 csv_ 接口，本文件不直接 fopen 数据文件。 */

int wh_format(char *dest, Warehouse *warehouse)
{
    if (dest == NULL || warehouse == NULL) {
        return ERR_NULL_PTR;
    }
    return str_format(dest, WMS_INPUT_CAP, "%s,%s,%s,%d,%s\n"
    , warehouse->code, warehouse->name, warehouse->location
    , warehouse->area, warehouse->manager);
}

int wh_add(Warehouse *warehouse)
{
    if (warehouse == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table*)malloc(sizeof(Table));
    csv_load(table, WMS_WHFILE_PATH);
    char warehouse_format[WMS_INPUT_CAP];
    wh_format(warehouse_format, warehouse);
    table_parse_row(table, warehouse_format);
    csv_save(table, WMS_WHFILE_PATH);
    csv_free(&table);
    return ERR_OK;
}

int wh_remove(int row)
{
    Table *table = (Table*)malloc(sizeof(Table));
    csv_load(table, WMS_WHFILE_PATH);
    if (row < 0 || row >= table->data_row) {
        csv_free(&table);
        return ERR_INVALID_ARG;
    }
    csv_save_remove(table, WMS_WHFILE_PATH, row);
    csv_free(&table);
    return ERR_OK;
}

int wh_update(int row, Warehouse *warehouse)
{
    Table *table = (Table*)malloc(sizeof(Table));
    csv_load(table, WMS_WHFILE_PATH);
    if (row < 0 || row >= table->data_row) {
        csv_free(&table);
        return ERR_INVALID_ARG;
    }
    char warehouse_format[WMS_INPUT_CAP];
    wh_format(warehouse_format, warehouse);
    table_parse_update_row(table, warehouse_format, row);
    csv_save(table, WMS_WHFILE_PATH);
    csv_free(&table);
    return ERR_OK;
}

int wh_list(void)
{
    Table *table = (Table*)malloc(sizeof(Table));
    csv_load(table, WMS_WHFILE_PATH);
    table_print_all(table);
    csv_free(&table);
    return ERR_OK;
}

int wh_search(const char *keywords)
{
    if (keywords == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table*)malloc(sizeof(Table));
    csv_load(table, WMS_WHFILE_PATH);
    table_print_all_by_keywords(table, keywords);
    csv_free(&table);
    return ERR_OK;
}

int wh_find(int row)
{
    Table *table = (Table*)malloc(sizeof(Table));
    csv_load(table, WMS_WHFILE_PATH);
    for (int i = 0; i < table->column; i++) {
        printf("%s : %s\n", table->th[i], table->td[row][i]);
    }
    csv_free(&table);
    return ERR_OK;
}

int wh_search_code(const char *code)
{
    if (code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table*)malloc(sizeof(Table));
    csv_load(table, WMS_WHFILE_PATH);
    for (int i = 0; i < table->data_row; i++) {
        if (str_cmp(table->td[i][WH_CODE], code) == 0) {
            return i;
        }
    }
    return -1;
}
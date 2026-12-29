/**
 * @file    warehouse.c
 * @brief   仓库信息管理的实现。标识符命名要求见 warehouse.h 顶部注释块。
 * @author  黄硕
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
#include "user.h"

#define WH_TABLE_WIDTH 20

/**
 * @brief  把一条仓库记录格式化成一行 CSV 文本（末尾带 '\n'）。
 * @param[out] dest       接收格式化结果的缓冲，至少 WMS_INPUT_CAP 字节
 * @param[in]  warehouse  待格式化的仓库记录
 * @return  同 str_format：ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_BUF_SMALL 缓冲不足
 * @note    字段顺序与 warehouse.csv 表头一致：编号,名称,位置,面积,管理员。
 */
int wh_format(char *dest, Warehouse *warehouse)
{
    if (dest == NULL || warehouse == NULL) {
        return ERR_NULL_PTR;
    }
    return str_format(dest, WMS_INPUT_CAP, "%s,%s,%s,%d,%s\n"
    , warehouse->code, warehouse->name, warehouse->location
    , warehouse->area, warehouse->manager);
}

/**
 * @brief  向 warehouse.csv 追加一条仓库记录。
 * @param[in]  warehouse  待录入的仓库记录，不可为 NULL
 * @return  ERR_OK 录入成功；ERR_NULL_PTR warehouse 为 NULL；ERR_NO_MEM 表对象分配失败；
 *          其余为 csv_load 的返回码
 * @note    内部按 csv_load、table_parse_row、csv_save、csv_free 的次序整表读改写；
 *          不检查编号是否重复，去重由调用方用 wh_search_code 完成；
 *          wh_format、table_parse_row 与 csv_save 的返回值未检查。
 */
int wh_add(Warehouse *warehouse)
{
    if (warehouse == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table*)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_WHFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    char warehouse_format[WMS_INPUT_CAP];
    wh_format(warehouse_format, warehouse);
    table_parse_row(table, warehouse_format);
    csv_save(table, WMS_WHFILE_PATH);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  删除 warehouse.csv 中指定数据行的仓库记录。
 * @param[in]  row  要删除的数据行下标（0 起，不含表头）
 * @return  ERR_OK 删除成功；ERR_INVALID_ARG row 越界；ERR_NO_MEM 表对象分配失败；
 *          其余为 csv_load 的返回码
 * @note    读入整表后用 csv_save_remove 跳过该行写回，最后释放表句柄；
 *          csv_save_remove 的返回值未检查。
 */
int wh_remove(int row)
{
    Table *table = (Table*)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_WHFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    if (row < 0 || row >= table->data_row) {
        csv_free(&table);
        return ERR_INVALID_ARG;
    }
    csv_save_remove(table, WMS_WHFILE_PATH, row);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  用新内容覆盖 warehouse.csv 中指定数据行的仓库记录。
 * @param[in]  row        要更新的数据行下标（0 起，不含表头）
 * @param[in]  warehouse  新的仓库记录，不可为 NULL
 * @return  ERR_OK 更新成功；ERR_INVALID_ARG row 越界；ERR_NO_MEM 表对象分配失败；
 *          其余为 csv_load 的返回码
 * @note    读入整表、整行重写后由 csv_save 写回，最后释放表句柄；
 *          未检查 warehouse 为 NULL，wh_format 与 csv_save 的返回值也未检查。
 */
int wh_update(int row, Warehouse *warehouse)
{
    Table *table = (Table*)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_WHFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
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

/**
 * @brief  列出 warehouse.csv 中全部仓库的记录。
 * @return  ERR_OK 已打印；ERR_NO_MEM 表对象分配失败；其余为 csv_load 的返回码
 * @note    经 table_print_all 打印整张表到控制台，不向调用方返回数据指针；
 *          table_print_all 的返回值未检查。
 */
int wh_list(void)
{
    Table *table = (Table*)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_WHFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    table_print_all(table, WH_TABLE_WIDTH);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  按关键字筛选并打印匹配的仓库记录。
 * @param[in]  keywords  关键字子串，不可为 NULL
 * @return  ERR_OK 成功；ERR_NULL_PTR keywords 为 NULL；ERR_NO_MEM 表对象分配失败；
 *          其余为 csv_load 的返回码
 * @note    任意一列包含关键字即算匹配，输出由 table_print_all_by_keywords 完成，
 *          其返回值未检查。
 */
int wh_search(const char *keywords)
{
    if (keywords == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table*)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_WHFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    table_print_all_by_keywords(table, keywords, WH_TABLE_WIDTH);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  打印指定数据行仓库的字段明细（表头名 : 字段值）。
 * @param[in]  row  数据行下标（0 起，不含表头）
 * @return  ERR_OK 已打印；ERR_INVALID_ARG row 越界；ERR_NO_MEM 表对象分配失败；
 *          其余为 csv_load 的返回码
 * @note    逐列 printf 输出；row 越界时释放表并返回 ERR_INVALID_ARG。
 */
int wh_find(int row)
{
    Table *table = (Table*)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_WHFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    if (row < 0 || row >= table->data_row) {
        csv_free(&table);
        return ERR_INVALID_ARG;
    }
    for (int i = 0; i < table->column; i++) {
        printf("%s : %s\n", table->th[i], table->td[row][i]);
    }
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  按仓库编号查找对应的数据行下标。
 * @param[in]  code  仓库编号，如 "W001"
 * @return  命中返回数据行下标（0 起）；未找到返回 -1；code 为 NULL 返回 ERR_NULL_PTR；
 *          ERR_NO_MEM 表对象分配失败；其余为 csv_load 的返回码
 * @note    逐行比较首列（WH_CODE）；只返回行下标，表数据不返回给调用方。
 */
int wh_search_code(const char *code)
{
    if (code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table*)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_WHFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    for (int i = 0; i < table->data_row; i++) {
        if (str_cmp(table->td[i][WH_CODE], code) == 0) {
            csv_free(&table);
            return i;
        }
    }
    csv_free(&table);
    return -1;
}
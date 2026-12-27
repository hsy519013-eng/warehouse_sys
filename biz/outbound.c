/**
 * @file    outbound.c
 * @brief   出库管理的实现。标识符命名要求见 outbound.h 顶部注释块。
 * @author  赵敏
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本文件包含 stock.h：出库过账要扣减库存，属规范（五）6 允许的被调模块依赖。
 */



/* TODO([姓名], 2026-12-04): 按 outbound.h 登记的清单实现函数体。
 *   ob_commit 扣减前先查可用量，不足返回 ERR_STOCK_SHORT 且不写任何一行（先校验后落库）；
 *   「拣货」「发货」暂不单独立函数，按状态推进处理，避免引入 pick / ship 这类白名单外动词。 */

 

#include "outbound.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "../common/config.h"
#include "../common/csv.h"
#include "../common/date.h"
#include "../common/error_code.h"
#include "../common/error_msg.h"
#include "../common/log.h"
#include "../common/str.h"
#include "../common/table.h"
#include "stock.h"
#include "user.h"

#define OB_TABLE_WIDTH 8

/**
 * @brief  把一条出库单按 outbound.csv 列顺序格式化成一行 CSV 文本（末尾带 '\n'）。
 * @param[out] dest     接收结果的缓冲，至少 WMS_INPUT_CAP 字节
 * @param[in]  ob_note  待格式化的出库单
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；其余为 date_format / str_format 返回码
 * @note    日期先经 date_format 转 "YYYY-MM-DD"；is_checked 映射为中文「是」/「否」；
 *          末尾 '\n' 为 table_parse_row 定位最后一列所必需，共 11 列。
 */
int ob_format(char *dest, OutboundNote *ob_note)
{
    if (dest == NULL || ob_note == NULL) {
        return ERR_NULL_PTR;
    }
    char date_text[WMS_DATE_LEN];
    int rc = date_format(&ob_note->date, date_text, WMS_DATE_LEN);
    if (rc != ERR_OK) {
        return rc;
    }
    return str_format(dest, WMS_INPUT_CAP,
        "%s,%s,%s,%s,%s,%d,%d,%s,%s,%s,%s\n",
        ob_note->code, date_text, ob_note->customer,
        ob_note->goods.name, ob_note->goods.specification,
        ob_note->goods.quantity, ob_note->goods.price,
        ob_note->manager, ob_note->destination,
        ob_note->warehouse_code,
        ob_note->is_checked ? "是" : "否");
}

/**
 * @brief  向 outbound.csv 追加一条出库记录。
 * @param[in]  ob_note  待录入的出库单，不可为 NULL
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_NO_MEM 表分配失败；
 *          其余为 csv_load / ob_format / table_parse_row / csv_save 的返回码
 * @note    按 csv_load、ob_format、table_parse_row、csv_save、csv_free 整表读改写；
 *          每步接返回码，失败提前释放表句柄。
 */
int ob_create(OutboundNote *ob_note)
{
    if (ob_note == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_OBFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    char row_text[WMS_INPUT_CAP];
    rc = ob_format(row_text, ob_note);
    if (rc == ERR_OK) {
        rc = table_parse_row(table, row_text);
    }
    if (rc == ERR_OK) {
        rc = csv_save(table, WMS_OBFILE_PATH);
    }
    csv_free(&table);
    return rc;
}

/**
 * @brief  按数据行下标删除一条出库记录。
 * @param[in]  row  数据行下标（0 起，不含表头）
 * @return  ERR_OK 成功；ERR_INVALID_ARG row 越界；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    用 csv_save_remove 跳过该行写回，最后释放表句柄。
 */
int ob_remove(int row)
{
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_OBFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    if (row < 0 || row >= table->data_row) {
        csv_free(&table);
        return ERR_INVALID_ARG;
    }
    rc = csv_save_remove(table, WMS_OBFILE_PATH, row);
    csv_free(&table);
    return rc;
}

/**
 * @brief  用新内容覆盖 outbound.csv 中指定数据行的出库记录。
 * @param[in]  row     数据行下标（0 起，不含表头）
 * @param[in]  ob_note 新的出库单，不可为 NULL
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_INVALID_ARG row 越界；
 *          ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    先校验 row 再格式化，整行重写后由 csv_save 覆盖写回。
 */
int ob_update(int row, OutboundNote *ob_note)
{
    if (ob_note == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_OBFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    if (row < 0 || row >= table->data_row) {
        csv_free(&table);
        return ERR_INVALID_ARG;
    }
    char row_text[WMS_INPUT_CAP];
    rc = ob_format(row_text, ob_note);
    if (rc == ERR_OK) {
        rc = table_parse_update_row(table, row_text, row);
    }
    if (rc == ERR_OK) {
        rc = csv_save(table, WMS_OBFILE_PATH);
    }
    csv_free(&table);
    return rc;
}

/**
 * @brief  列出 outbound.csv 中全部出库记录。
 * @return  ERR_OK 已打印；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    经 table_print_all 输出对齐，业务代码不手写空格。
 */
int ob_list(void)
{
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_OBFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    table_print_all(table, OB_TABLE_WIDTH);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  列出所有未审批（is_checked 为 0，即「否」）的出库记录。
 * @return  ERR_OK 扫描完成；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    命中第一行时才打印表头；全部已审批时输出提示。
 */
int ob_list_unchecked(void)
{
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_OBFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    int has_unchecked = 0;
    for (int i = 0; i < table->data_row; i++) {
        if (str_cmp(table->td[i][OB_IS_CHECKED], "否") == 0) {
            if (!has_unchecked) {
                table_print_header(table, OB_TABLE_WIDTH);
                has_unchecked = 1;
            }
            table_print_row(table, i, OB_TABLE_WIDTH);
        }
    }
    if (!has_unchecked) {
        printf("当前无未审批出库记录\n");
    }
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  按关键字筛选并打印匹配的出库记录。
 * @param[in]  keywords  关键字子串，不可为 NULL
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    任意一列包含关键字即算匹配。
 */
int ob_search(const char *keywords)
{
    if (keywords == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_OBFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    table_print_all_by_keywords(table, keywords, OB_TABLE_WIDTH);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  打印指定数据行出库单的字段明细（表头名 : 字段值）。
 * @param[in]  row  数据行下标（0 起）
 * @return  ERR_OK 已打印；ERR_INVALID_ARG row 越界；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    先校验 row，避免像 wh_find 那样越界读。
 */
int ob_find(int row)
{
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_OBFILE_PATH);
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
 * @brief  按出库单号精确查找对应的数据行下标。
 * @param[in]  code  出库单号，如 "OB001"
 * @return  命中返回数据行下标（0 起）；未找到返回 -1；code 为 NULL 返回 ERR_NULL_PTR；
 *          ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    逐行比较 OB_CODE 列；只返回行下标，表数据不返回给调用方。
 */
int ob_search_code(const char *code)
{
    if (code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_OBFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    for (int i = 0; i < table->data_row; i++) {
        if (str_cmp(table->td[i][OB_CODE], code) == 0) {
            csv_free(&table);
            return i;
        }
    }
    csv_free(&table);
    return -1;
}

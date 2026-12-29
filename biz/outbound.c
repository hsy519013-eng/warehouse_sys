/**
 * @file    outbound.c
 * @brief   出库管理的实现。标识符命名要求见 outbound.h 顶部注释块。
 * @author  赵敏
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本文件包含 stock.h 并在出库审核（ob_check）通过时调用 st_adjust_quantity 扣减
 *          库存，属规范（五）6 允许的「被调模块的头」依赖。
 */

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
#include "../common/num.h"
#include "../common/str.h"
#include "../common/table.h"
#include "stock.h"
#include "user.h"

#define OB_TABLE_WIDTH 8

/**
 * @brief  判断指定数据行是否属于给定仓库。
 * @param[in]  p_table           已载入的内存表
 * @param[in]  row               数据行下标（0 起）
 * @param[in]  p_warehouse_code  目标仓库编号；为 NULL 时不限制仓库（全部）
 * @return  1 属于（或未限制仓库）；0 不属于
 * @note    只比较 OB_WAREHOUSE_CODE 列，调用方需保证 row 在范围内。
 */
static int s_is_in_warehouse(const Table *p_table, int row, const char *p_warehouse_code)
{
    if (p_warehouse_code == NULL) {
        return 1;
    }
    return str_cmp(p_table->td[row][OB_WAREHOUSE_CODE], p_warehouse_code) == 0;
}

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
 * @param[in]  warehouse_code  仓库编号；非 NULL 时覆盖 ob_note->warehouse_code，
 *                             为 NULL 时沿用 ob_note->warehouse_code
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_NO_MEM 表分配失败；
 *          其余为 csv_load / ob_format / table_parse_row / csv_save 的返回码
 * @note    按 csv_load、ob_format、table_parse_row、csv_save、csv_free 整表读改写；
 *          每一步都接返回码，失败提前释放表句柄。
 */
int ob_create(OutboundNote *ob_note, const char *warehouse_code)
{
    if (ob_note == NULL) {
        return ERR_NULL_PTR;
    }
    if (warehouse_code != NULL) {
        str_copy(ob_note->warehouse_code, warehouse_code, 0, -1);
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
 * @param[in]  row             数据行下标（0 起，不含表头）
 * @param[in]  warehouse_code  仓库编号；非 NULL 时该行必须属于该仓库，否则返回 ERR_NOT_FOUND
 * @return  ERR_OK 成功；ERR_INVALID_ARG row 越界；ERR_NOT_FOUND 该行不属于指定仓库；
 *          ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    用 csv_save_remove 跳过该行写回，最后释放表句柄。
 */
int ob_remove(int row, const char *warehouse_code)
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
    if (!s_is_in_warehouse(table, row, warehouse_code)) {
        csv_free(&table);
        return ERR_NOT_FOUND;
    }
    rc = csv_save_remove(table, WMS_OBFILE_PATH, row);
    csv_free(&table);
    return rc;
}

/**
 * @brief  用新内容覆盖 outbound.csv 中指定数据行的出库记录。
 * @param[in]  row     数据行下标（0 起，不含表头）
 * @param[in]  ob_note 新的出库单，不可为 NULL
 * @param[in]  warehouse_code  仓库编号；非 NULL 时该行必须属于该仓库，并写入
 *                             ob_note->warehouse_code；NULL 时不限制仓库
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_INVALID_ARG row 越界；
 *          ERR_NOT_FOUND 该行不属于指定仓库；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    先校验 row 与仓库归属，审批状态保持原值（审核只能经 ob_check），整行重写后
 *          由 csv_save 覆盖写回。
 */
int ob_update(int row, OutboundNote *ob_note, const char *warehouse_code)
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
    if (!s_is_in_warehouse(table, row, warehouse_code)) {
        csv_free(&table);
        return ERR_NOT_FOUND;
    }
    ob_note->is_checked = str_cmp(table->td[row][OB_IS_CHECKED], "是") == 0 ? 1 : 0;
    if (warehouse_code != NULL) {
        str_copy(ob_note->warehouse_code, warehouse_code, 0, -1);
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
 * @brief  按数据行下标审核出库单：审批状态置为「是」，并按货物名称与规格扣减所属仓库库存。
 * @param[in]  row             数据行下标（0 起，不含表头）
 * @param[in]  warehouse_code  仓库编号；非 NULL 时该行必须属于该仓库，NULL 时不限制仓库
 * @return  ERR_OK 成功；ERR_INVALID_ARG row 越界或货物数量不是正整数；
 *          ERR_NOT_FOUND 该行不属于指定仓库，或所属仓库中无对应商品；ERR_BAD_STATE 该单已审核；
 *          ERR_STOCK_SHORT 库存不足以扣减；ERR_NO_MEM 表分配失败；
 *          其余为 csv_load / csv_save 返回码
 * @note    只改写 OB_IS_CHECKED 列为「是」，其余列保持原值；通过 st_adjust_quantity 按
 *          OB_NAME、OB_SPECIFICATION、OB_WAREHOUSE_CODE 扣减 OB_QUANTITY 件库存，
 *          库存不足时不改审批状态；单据保存失败时以相反数量回滚库存；已审批的单据不可重复审核。
 */
int ob_check(int row, const char *warehouse_code)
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
    if (!s_is_in_warehouse(table, row, warehouse_code)) {
        csv_free(&table);
        return ERR_NOT_FOUND;
    }
    if (str_cmp(table->td[row][OB_IS_CHECKED], "是") == 0) {
        csv_free(&table);
        return ERR_BAD_STATE;
    }
    int quantity = 0;
    rc = num_parse_int(table->td[row][OB_QUANTITY], &quantity);
    if (rc != ERR_OK || quantity <= 0) {
        csv_free(&table);
        return rc != ERR_OK ? rc : ERR_INVALID_ARG;
    }
    rc = st_adjust_quantity(table->td[row][OB_NAME], table->td[row][OB_SPECIFICATION],
        -quantity, table->td[row][OB_WAREHOUSE_CODE]);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    str_copy(table->td[row][OB_IS_CHECKED], "是", 0, -1);
    rc = csv_save(table, WMS_OBFILE_PATH);
    if (rc != ERR_OK) {
        st_adjust_quantity(table->td[row][OB_NAME], table->td[row][OB_SPECIFICATION],
            quantity, table->td[row][OB_WAREHOUSE_CODE]);
    }
    csv_free(&table);
    return rc;
}

/**
 * @brief  列出 outbound.csv 中的出库记录；warehouse_code 非 NULL 时只列该仓库。
 * @param[in]  warehouse_code  仓库编号；为 NULL 时列出全部
 * @return  ERR_OK 已打印；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    经 table_print_row 对齐输出，表头与分隔线照常打印。
 */
int ob_list(const char *warehouse_code)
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
    table_print_splitline(table, OB_TABLE_WIDTH);
    table_print_header(table, OB_TABLE_WIDTH);
    table_print_splitline(table, OB_TABLE_WIDTH);
    for (int i = 0; i < table->data_row; i++) {
        if (s_is_in_warehouse(table, i, warehouse_code)) {
            table_print_row(table, i, OB_TABLE_WIDTH);
        }
    }
    table_print_splitline(table, OB_TABLE_WIDTH);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  列出所有未审批（is_checked 为「否」）的出库记录；warehouse_code 非 NULL 时只列该仓库。
 * @param[in]  warehouse_code  仓库编号；为 NULL 时列出全部
 * @return  ERR_OK 有未审批记录并已打印；-1 无未审批记录（已打印提示）；ERR_NO_MEM 表分配失败；
 *          其余为 csv_load 返回码
 * @note    同时满足「否」与仓库过滤时才打印，第一行命中时才打印表头；全部命中为空时输出提示。
 */
int ob_list_unchecked(const char *warehouse_code)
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
        if (str_cmp(table->td[i][OB_IS_CHECKED], "否") == 0 &&
            s_is_in_warehouse(table, i, warehouse_code)) {
            if (!has_unchecked) {
                table_print_header(table, OB_TABLE_WIDTH);
                has_unchecked = 1;
            }
            table_print_row(table, i, OB_TABLE_WIDTH);
        }
    }
    if (!has_unchecked) {
        printf("当前无未审批出库记录\n");
        csv_free(&table);
        return -1;
    }
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  按关键字筛选并打印匹配的出库记录；warehouse_code 非 NULL 时只在该仓库内筛选。
 * @param[in]  keywords        关键字子串，不可为 NULL
 * @param[in]  warehouse_code  仓库编号；为 NULL 时筛选全部
 * @return  ERR_OK 成功；ERR_NULL_PTR keywords 为空；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    先过仓库过滤，再看任意一列是否包含关键字。
 */
int ob_search(const char *keywords, const char *warehouse_code)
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
    table_print_splitline(table, OB_TABLE_WIDTH);
    table_print_header(table, OB_TABLE_WIDTH);
    table_print_splitline(table, OB_TABLE_WIDTH);
    for (int i = 0; i < table->data_row; i++) {
        if (!s_is_in_warehouse(table, i, warehouse_code)) {
            continue;
        }
        int is_sub = 0;
        for (int j = 0; j < table->column; j++) {
            if (str_find(table->td[i][j], keywords) >= 0) {
                is_sub = 1;
                break;
            }
        }
        if (is_sub) {
            table_print_row(table, i, OB_TABLE_WIDTH);
        }
    }
    table_print_splitline(table, OB_TABLE_WIDTH);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  打印指定数据行出库单的字段明细（表头名 : 字段值）。
 * @param[in]  row             数据行下标（0 起）
 * @param[in]  warehouse_code  仓库编号；非 NULL 时该行必须属于该仓库
 * @return  ERR_OK 已打印；ERR_INVALID_ARG row 越界；ERR_NOT_FOUND 该行不属于指定仓库；
 *          ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    先校验 row 与仓库归属，再逐列打印。
 */
int ob_find(int row, const char *warehouse_code)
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
    if (!s_is_in_warehouse(table, row, warehouse_code)) {
        csv_free(&table);
        return ERR_NOT_FOUND;
    }
    for (int i = 0; i < table->column; i++) {
        printf("%s : %s\n", table->th[i], table->td[row][i]);
    }
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  按出库单号精确查找对应的数据行下标；warehouse_code 非 NULL 时只在该仓库中查找。
 * @param[in]  code            出库单号，如 "OB001"，不可为 NULL
 * @param[in]  warehouse_code  仓库编号；为 NULL 时不限制仓库
 * @return  命中返回数据行下标（0 起）；未找到返回 -1；code 为 NULL 返回 ERR_NULL_PTR；
 *          ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    编号与仓库归属同时匹配才算命中。
 */
int ob_search_code(const char *code, const char *warehouse_code)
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
        if (str_cmp(table->td[i][OB_CODE], code) == 0 &&
            s_is_in_warehouse(table, i, warehouse_code)) {
            csv_free(&table);
            return i;
        }
    }
    csv_free(&table);
    return -1;
}

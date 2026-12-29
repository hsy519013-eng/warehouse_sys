/**
 * @file    stock.c
 * @brief   库存管理的实现。标识符命名要求见 stock.h 顶部注释块。
 * @author  赵敏
 * @date    2026-12-04
 * @version 1.0.0
 */
// 下面写函数定义
// 尽量用已有的函数
// 写法和warehouse.c类似,可做参考

#include "stock.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "../common/config.h"
#include "../common/csv.h"
#include "../common/error_code.h"
#include "../common/error_msg.h"
#include "../common/log.h"
#include "../common/num.h"
#include "../common/str.h"
#include "../common/table.h"
#include "user.h"

#define WMS_STOCK_TABLE_WIDTH 8

static int s_find_row_by_code(const Table *p_table, const char *p_code);

/**
 * @brief  判断指定数据行是否属于给定仓库。
 * @param[in]  p_table           已载入的内存表
 * @param[in]  row               数据行下标（0 起）
 * @param[in]  p_warehouse_code  目标仓库编号；为 NULL 时视为不限制仓库
 * @return  1 属于（或未限制仓库）；0 不属于
 * @note    只比较 ST_WAREHOUSE_CODE 列，调用方需保证 row 在范围内。
 */
static int s_is_in_warehouse(const Table *p_table, int row, const char *p_warehouse_code)
{
    if (p_warehouse_code == NULL) {
        return 1;
    }
    return str_cmp(p_table->td[row][ST_WAREHOUSE_CODE], p_warehouse_code) == 0;
}

/**
 * @brief  按商品编号在内存表中查数据行下标。
 * @param[in]  p_table  已载入的内存表
 * @param[in]  p_code   商品编号
 * @return  命中返回数据行下标（0 起）；未找到返回 -1
 * @note    比较首列 ST_CODE，不修改表内容。
 */
static int s_find_row_by_code(const Table *p_table, const char *p_code)
{
    for (int i = 0; i < p_table->data_row; i++) {
        if (str_cmp(p_table->td[i][ST_CODE], p_code) == 0) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief  把一条库存记录格式化成一行 CSV 文本（末尾带 '\n'）。
 * @param[out] dest   接收结果的缓冲，至少 WMS_INPUT_CAP 字节
 * @param[in]  stock  待格式化的库存记录
 * @return  同 str_format：ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_BUF_SMALL 缓冲不足
 * @note    字段顺序与 stockitem.csv 表头一致，共 11 列。
 */
int st_format(char *dest, StockItem *stock)
{
    if (dest == NULL || stock == NULL) {
        return ERR_NULL_PTR;
    }
    return str_format(dest, WMS_INPUT_CAP,
        "%s,%s,%s,%d,%d,%d,%d,%d,%s,%s,%d\n",
        stock->code, stock->name, stock->specification,
        stock->quantity, stock->low_limit, stock->high_limit,
        stock->purchase_price, stock->selling_price,
        stock->warehouse_code, stock->location, stock->is_shelved);
}

/**
 * @brief  向 stockitem.csv 追加一条商品记录。
 * @param[in]  stock           待录入的库存记录，不可为 NULL
 * @param[in]  warehouse_code  所属仓库编号，不可为 NULL，写入 stock->warehouse_code
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    按 csv_load、st_format、table_parse_row、csv_save、csv_free 整表读改写；
 *          每步都接返回码，失败提前释放表句柄。
 */
int st_add(StockItem *stock, const char *warehouse_code)
{
    if (stock == NULL || warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    str_copy(stock->warehouse_code, warehouse_code, 0, -1);
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_SIFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    char row_text[WMS_INPUT_CAP];
    rc = st_format(row_text, stock);
    if (rc == ERR_OK) {
        rc = table_parse_row(table, row_text);
    }
    if (rc == ERR_OK) {
        rc = csv_save(table, WMS_SIFILE_PATH);
    }
    csv_free(&table);
    return rc;
}

/**
 * @brief  按数据行下标删除一条商品记录。
 * @param[in]  row             数据行下标（0 起，不含表头）
 * @param[in]  warehouse_code  所属仓库编号，不可为 NULL；不属于该仓库返回 ERR_NOT_FOUND
 * @return  ERR_OK 成功；ERR_NULL_PTR 仓库编号为空；ERR_INVALID_ARG row 越界；
 *          ERR_NOT_FOUND 该行不属于指定仓库；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    用 csv_save_remove 跳过该行写回。
 */
int st_remove(int row, const char *warehouse_code)
{
    if (warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_SIFILE_PATH);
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
    rc = csv_save_remove(table, WMS_SIFILE_PATH, row);
    csv_free(&table);
    return rc;
}

/**
 * @brief  按数据行下标修改商品信息（不含上架状态 is_shelved）。
 * @param[in]  row             数据行下标（0 起）
 * @param[in]  stock           新的商品信息，不可为 NULL
 * @param[in]  warehouse_code  所属仓库编号，不可为 NULL；写入 stock->warehouse_code
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_INVALID_ARG row 越界；
 *          ERR_NOT_FOUND 该行不属于指定仓库；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    先备份原 ST_IS_SHELVED 列，整行覆盖后再写回，避免修改商品信息时误改上架状态。
 */
int st_update(int row, StockItem *stock, const char *warehouse_code)
{
    if (stock == NULL || warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_SIFILE_PATH);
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
    str_copy(stock->warehouse_code, warehouse_code, 0, -1);
    char shelved_text[WMS_TABLE_LEN];
    str_copy(shelved_text, table->td[row][ST_IS_SHELVED], 0, -1);
    char row_text[WMS_INPUT_CAP];
    rc = st_format(row_text, stock);
    if (rc == ERR_OK) {
        rc = table_parse_update_row(table, row_text, row);
    }
    if (rc == ERR_OK) {
        str_copy(table->td[row][ST_IS_SHELVED], shelved_text, 0, -1);
        rc = csv_save(table, WMS_SIFILE_PATH);
    }
    csv_free(&table);
    return rc;
}

/**
 * @brief  按数据行下标只修改上架状态列（1 上架、0 下架）。
 * @param[in]  row             数据行下标（0 起）
 * @param[in]  stock           取 stock->is_shelved 作为新状态
 * @param[in]  warehouse_code  所属仓库编号，不可为 NULL；不属于该仓库返回 ERR_NOT_FOUND
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_INVALID_ARG row 越界或状态非 0/1；
 *          ERR_NOT_FOUND 该行不属于指定仓库；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    上架、下架菜单共用本函数，只动 ST_IS_SHELVED 一格。
 */
int st_update_shelved(int row, StockItem *stock, const char *warehouse_code)
{
    if (stock == NULL || warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    if (stock->is_shelved != 0 && stock->is_shelved != 1) {
        return ERR_INVALID_ARG;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_SIFILE_PATH);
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
    str_format(table->td[row][ST_IS_SHELVED], WMS_TABLE_LEN,
        "%d", stock->is_shelved);
    rc = csv_save(table, WMS_SIFILE_PATH);
    csv_free(&table);
    return rc;
}

/**
 * @brief  列出指定仓库的库存记录。
 * @param[in]  warehouse_code  仓库编号，不可为 NULL
 * @return  ERR_OK 已打印；ERR_NULL_PTR 仓库编号为空；ERR_NO_MEM 表分配失败；
 *          其余为 csv_load 返回码
 * @note    只打印 ST_WAREHOUSE_CODE 等于 warehouse_code 的行，表头与分隔线照常输出。
 */
int st_list(const char *warehouse_code)
{
    if (warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_SIFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    table_print_splitline(table, WMS_STOCK_TABLE_WIDTH);
    table_print_header(table, WMS_STOCK_TABLE_WIDTH);
    table_print_splitline(table, WMS_STOCK_TABLE_WIDTH);
    for (int i = 0; i < table->data_row; i++) {
        if (s_is_in_warehouse(table, i, warehouse_code)) {
            table_print_row(table, i, WMS_STOCK_TABLE_WIDTH);
        }
    }
    table_print_splitline(table, WMS_STOCK_TABLE_WIDTH);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  按关键字筛选并打印指定仓库中匹配的库存记录。
 * @param[in]  keywords        关键字子串，不可为 NULL
 * @param[in]  warehouse_code  仓库编号，不可为 NULL
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    仅匹配指定仓库的行；任意一列包含关键字即算匹配。
 */
int st_search(const char *keywords, const char *warehouse_code)
{
    if (keywords == NULL || warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_SIFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    table_print_splitline(table, WMS_STOCK_TABLE_WIDTH);
    table_print_header(table, WMS_STOCK_TABLE_WIDTH);
    table_print_splitline(table, WMS_STOCK_TABLE_WIDTH);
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
            table_print_row(table, i, WMS_STOCK_TABLE_WIDTH);
        }
    }
    table_print_splitline(table, WMS_STOCK_TABLE_WIDTH);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  打印指定数据行商品的字段明细（表头名 : 字段值）。
 * @param[in]  row             数据行下标（0 起）
 * @param[in]  warehouse_code  仓库编号，不可为 NULL；不属于该仓库返回 ERR_NOT_FOUND
 * @return  ERR_OK 已打印；ERR_NULL_PTR 仓库编号为空；ERR_INVALID_ARG row 越界；
 *          ERR_NOT_FOUND 该行不属于指定仓库；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    先校验 row 与仓库归属，再逐列打印。
 */
int st_find(int row, const char *warehouse_code)
{
    if (warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_SIFILE_PATH);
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
 * @brief  按商品编号在指定仓库中精确查找对应商品行。
 * @param[in]  code            商品编号，如 "G001"，不可为 NULL
 * @param[in]  warehouse_code  仓库编号，不可为 NULL
 * @return  命中返回数据行下标（0 起）；未找到返回 -1；参数为空返回 ERR_NULL_PTR；
 *          ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    编号与 ST_WAREHOUSE_CODE 同时匹配才算命中。
 */
int st_search_code(const char *code, const char *warehouse_code)
{
    if (code == NULL || warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_SIFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    int row = -1;
    for (int i = 0; i < table->data_row; i++) {
        if (str_cmp(table->td[i][ST_CODE], code) == 0 &&
            s_is_in_warehouse(table, i, warehouse_code)) {
            row = i;
            break;
        }
    }
    csv_free(&table);
    return row;
}

/**
 * @brief  扫描指定仓库中库存数量是否低于预警下限或高于上限，列出预警商品。
 * @param[in]  warehouse_code  仓库编号，不可为 NULL
 * @return  ERR_OK 扫描完成；ERR_NULL_PTR 仓库编号为空；ERR_NO_MEM 表分配失败；
 *          其余为 csv_load 返回码
 * @note    只扫描指定仓库的行；数量、上下限先经 num_parse_int 转数值（禁用 atoi），
 *          命中才打印表头与行。
 */
int st_warn(const char *warehouse_code)
{
    if (warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_SIFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    int has_warn = 0;
    for (int i = 0; i < table->data_row; i++) {
        if (!s_is_in_warehouse(table, i, warehouse_code)) {
            continue;
        }
        int quantity = 0;
        int low_limit = 0;
        int high_limit = 0;
        if (num_parse_int(table->td[i][ST_QUANTITY], &quantity) != ERR_OK ||
            num_parse_int(table->td[i][ST_LOW_LIMIT], &low_limit) != ERR_OK ||
            num_parse_int(table->td[i][ST_HIGH_LIMIT], &high_limit) != ERR_OK) {
            continue;
        }
        if (quantity < low_limit || quantity > high_limit) {
            if (!has_warn) {
                table_print_header(table, WMS_STOCK_TABLE_WIDTH);
                has_warn = 1;
            }
            table_print_row(table, i, WMS_STOCK_TABLE_WIDTH);
        }
    }
    if (!has_warn) {
        printf("当前无预警商品\n");
    }
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  核对校验 CSV 与指定仓库的系统数量，生成差异 CSV（编号,系统数量,实际数量）并打印。
 * @param[in]  src_scan_csvfile    校验 CSV（第一列编号、第二列实际数量）
 * @param[in]  dest_differ_csvfile 差异 CSV 目标路径，如 "temp/differ.csv"
 * @param[in]  warehouse_code      仓库编号，不可为 NULL；只核对属于该仓库的商品
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_NO_MEM 表分配失败；其余为 csv_load/csv_save 返回码
 * @note    三张表同时在堆上，任一分配失败须把已分配的逐张释放；调用方保证 temp 目录存在。
 */
int st_scan(const char *src_scan_csvfile, const char *dest_differ_csvfile, const char *warehouse_code)
{
    if (src_scan_csvfile == NULL || dest_differ_csvfile == NULL || warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *scan = (Table *)malloc(sizeof(Table));
    Table *stock = (Table *)malloc(sizeof(Table));
    Table *differ = (Table *)malloc(sizeof(Table));
    if (scan == NULL || stock == NULL || differ == NULL) {
        free(scan);
        free(stock);
        free(differ);
        return ERR_NO_MEM;
    }
    int rc = csv_load(scan, src_scan_csvfile);
    if (rc == ERR_OK) {
        rc = csv_load(stock, WMS_SIFILE_PATH);
    }
    if (rc == ERR_OK) {
        str_copy(differ->th[0], "编号", 0, -1);
        str_copy(differ->th[1], "系统数量", 0, -1);
        str_copy(differ->th[2], "实际数量", 0, -1);
        differ->column = 3;
        differ->data_row = 0;
    }
    char line[WMS_INPUT_CAP];
    for (int i = 0; rc == ERR_OK && i < scan->data_row; i++) {
        int stock_row = s_find_row_by_code(stock, scan->td[i][0]);
        if (stock_row < 0 || !s_is_in_warehouse(stock, stock_row, warehouse_code)) {
            continue;
        }
        rc = str_format(line, WMS_INPUT_CAP, "%s,%s,%s\n",
            scan->td[i][0], stock->td[stock_row][ST_QUANTITY], scan->td[i][1]);
        if (rc == ERR_OK) {
            rc = table_parse_row(differ, line);
        }
    }
    if (rc == ERR_OK) {
        rc = csv_save(differ, dest_differ_csvfile);
    }
    if (rc == ERR_OK) {
        table_print_all(differ, WMS_STOCK_TABLE_WIDTH);
    }
    csv_free(&scan);
    csv_free(&stock);
    csv_free(&differ);
    return rc;
}

/**
 * @brief  按差异 CSV 中的实际数量更新指定仓库商品的系统数量。
 * @param[in]  dest_differ_csvfile  差异 CSV 路径（编号,系统数量,实际数量）
 * @param[in]  warehouse_code       仓库编号，不可为 NULL；只更新属于该仓库的商品
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_NO_MEM 表分配失败；其余为 csv_load/csv_save 返回码
 * @note    取差异表第 3 列覆盖库存表 ST_QUANTITY，编号未命中或不属于该仓库的行跳过。
 */
int st_adjust(const char *dest_differ_csvfile, const char *warehouse_code)
{
    if (dest_differ_csvfile == NULL || warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *differ = (Table *)malloc(sizeof(Table));
    Table *stock = (Table *)malloc(sizeof(Table));
    if (differ == NULL || stock == NULL) {
        free(differ);
        free(stock);
        return ERR_NO_MEM;
    }
    int rc = csv_load(differ, dest_differ_csvfile);
    if (rc == ERR_OK) {
        rc = csv_load(stock, WMS_SIFILE_PATH);
    }
    for (int i = 0; rc == ERR_OK && i < differ->data_row; i++) {
        int stock_row = s_find_row_by_code(stock, differ->td[i][0]);
        if (stock_row < 0 || !s_is_in_warehouse(stock, stock_row, warehouse_code)) {
            continue;
        }
        str_copy(stock->td[stock_row][ST_QUANTITY], differ->td[i][2], 0, -1);
    }
    if (rc == ERR_OK) {
        rc = csv_save(stock, WMS_SIFILE_PATH);
    }
    csv_free(&differ);
    csv_free(&stock);
    return rc;
}

/**
 * @brief  按商品名称与规格调整指定仓库中该商品的数量。
 * @param[in]  name             商品名称，不可为 NULL
 * @param[in]  specification    商品规格，不可为 NULL
 * @param[in]  delta            数量变化量（正数增加、负数减少）
 * @param[in]  warehouse_code   所属仓库编号，不可为 NULL
 * @return  ERR_OK 成功；ERR_NULL_PTR 参数为空；ERR_INVALID_ARG 现有数量解析失败；
 *          ERR_NOT_FOUND 该仓库中无对应商品；ERR_STOCK_SHORT 调整后数量小于 0；
 *          ERR_OVERFLOW 调整后数量超过上限；ERR_NO_MEM 表分配失败；
 *          其余为 csv_load / csv_save 返回码
 * @note    在 ST_WAREHOUSE_CODE、ST_NAME、ST_SPECIFICATION 同时匹配的行上改写 ST_QUANTITY；
 *          名称与规格在同一仓库内重复时只调整第一条；审核过账由 ib_check / ob_check 调用。
 */
int st_adjust_quantity(const char *name, const char *specification, int delta, const char *warehouse_code)
{
    if (name == NULL || specification == NULL || warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *table = (Table *)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, WMS_SIFILE_PATH);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    int stock_row = -1;
    for (int i = 0; i < table->data_row; i++) {
        if (s_is_in_warehouse(table, i, warehouse_code) &&
            str_cmp(table->td[i][ST_NAME], name) == 0 &&
            str_cmp(table->td[i][ST_SPECIFICATION], specification) == 0) {
            stock_row = i;
            break;
        }
    }
    if (stock_row < 0) {
        csv_free(&table);
        return ERR_NOT_FOUND;
    }
    int quantity = 0;
    rc = num_parse_int(table->td[stock_row][ST_QUANTITY], &quantity);
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    long long new_quantity = (long long)quantity + delta;
    if (new_quantity < 0) {
        csv_free(&table);
        return ERR_STOCK_SHORT;
    }
    if (new_quantity > WMS_NUM_HIGH_LIMIT(int)) {
        csv_free(&table);
        return ERR_OVERFLOW;
    }
    str_format(table->td[stock_row][ST_QUANTITY], WMS_TABLE_LEN, "%d", (int)new_quantity);
    rc = csv_save(table, WMS_SIFILE_PATH);
    csv_free(&table);
    return rc;
}

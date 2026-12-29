/**
 * @file    report.c
 * @brief   报表统计的实现。标识符命名要求见 report.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    数据直接来自 csv 下的业务表：库存取自 stockitem.csv，期间入/出库取自
 *          inbound.csv / outbound.csv；goods_report.csv 落在 temp 下供核对。
 */

#include "report.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "../common/config.h"
#include "../common/csv.h"
#include "../common/date.h"
#include "../common/error_code.h"
#include "../common/num.h"
#include "../common/str.h"
#include "../common/table.h"
#include "inbound.h"
#include "outbound.h"
#include "stock.h"

#define WMS_REPORT_TABLE_WIDTH 8

/**
 * @brief  输出库存报表：商品种类、总库存、库存成本、库存市值、潜在毛利、
 *         期间入库、期间出库、超上下限商品数。
 * @param[in]  warehouse_code  仓库编号，不可为 NULL；只统计该仓库
 * @return  ERR_OK 成功；ERR_NULL_PTR warehouse_code 为空；ERR_NO_MEM 表分配失败；
 *          ERR_INVALID_ARG 库存表数值字段非法；其余为 csv_load 返回码
 * @note    期间入库、期间出库统计该仓库在 inbound.csv / outbound.csv 的全部记录
 *          （不区分是否审批）；超上下限按数量 < 下限或 > 上限判定。
 */
int rp_print_stock(const char *warehouse_code)
{
    if (warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    Table *p_stock = (Table *)malloc(sizeof(Table));
    Table *p_inbound = (Table *)malloc(sizeof(Table));
    Table *p_outbound = (Table *)malloc(sizeof(Table));
    if (p_stock == NULL || p_inbound == NULL || p_outbound == NULL) {
        free(p_stock);
        free(p_inbound);
        free(p_outbound);
        return ERR_NO_MEM;
    }
    int rc = csv_load(p_stock, WMS_SIFILE_PATH);
    if (rc == ERR_OK) {
        rc = csv_load(p_inbound, WMS_IBFILE_PATH);
    }
    if (rc == ERR_OK) {
        rc = csv_load(p_outbound, WMS_OBFILE_PATH);
    }
    int goods_count = 0;
    long long total_quantity = 0;
    long long stock_cost = 0;
    long long stock_value = 0;
    long long inbound_quantity = 0;
    long long outbound_quantity = 0;
    int warn_count = 0;
    for (int i = 0; rc == ERR_OK && i < p_stock->data_row; i++) {
        if (str_cmp(p_stock->td[i][ST_WAREHOUSE_CODE], warehouse_code) != 0) {
            continue;
        }
        int quantity = 0;
        int low_limit = 0;
        int high_limit = 0;
        int purchase_price = 0;
        int selling_price = 0;
        if (num_parse_int(p_stock->td[i][ST_QUANTITY], &quantity) != ERR_OK ||
            num_parse_int(p_stock->td[i][ST_LOW_LIMIT], &low_limit) != ERR_OK ||
            num_parse_int(p_stock->td[i][ST_HIGH_LIMIT], &high_limit) != ERR_OK ||
            num_parse_int(p_stock->td[i][ST_PURCHASE_PRICE], &purchase_price) != ERR_OK ||
            num_parse_int(p_stock->td[i][ST_SELLING_PRICE], &selling_price) != ERR_OK) {
            rc = ERR_INVALID_ARG;
            break;
        }
        goods_count++;
        total_quantity += quantity;
        stock_cost += (long long)quantity * purchase_price;
        stock_value += (long long)quantity * selling_price;
        if (quantity < low_limit || quantity > high_limit) {
            warn_count++;
        }
    }
    for (int i = 0; rc == ERR_OK && i < p_inbound->data_row; i++) {
        if (str_cmp(p_inbound->td[i][IB_WAREHOUSE_CODE], warehouse_code) != 0) {
            continue;
        }
        int quantity = 0;
        if (num_parse_int(p_inbound->td[i][IB_QUANTITY], &quantity) != ERR_OK) {
            rc = ERR_INVALID_ARG;
            break;
        }
        inbound_quantity += quantity;
    }
    for (int i = 0; rc == ERR_OK && i < p_outbound->data_row; i++) {
        if (str_cmp(p_outbound->td[i][OB_WAREHOUSE_CODE], warehouse_code) != 0) {
            continue;
        }
        int quantity = 0;
        if (num_parse_int(p_outbound->td[i][OB_QUANTITY], &quantity) != ERR_OK) {
            rc = ERR_INVALID_ARG;
            break;
        }
        outbound_quantity += quantity;
    }
    if (rc == ERR_OK) {
        printf("商品种类: %d 种\n", goods_count);
        printf("总库存: %I64d 件\n", total_quantity);
        printf("库存成本: %I64d 元\n", stock_cost);
        printf("库存市值: %I64d 元\n", stock_value);
        printf("潜在毛利: %I64d 元\n", stock_value - stock_cost);
        printf("期间入库: %I64d 件\n", inbound_quantity);
        printf("期间出库: %I64d 件\n", outbound_quantity);
        printf("超上下限商品数: %d 种\n", warn_count);
    }
    csv_free(&p_stock);
    csv_free(&p_inbound);
    csv_free(&p_outbound);
    return rc;
}

/**
 * @brief  输出订单报表：入库与出库的订单数、数量、金额、已审批/未审批数、
 *         订单总数、订单总金额与订单日期范围。
 * @param[in]  warehouse_code  仓库编号，不可为 NULL；只统计该仓库
 * @param[in]  date_left       统计起始日期（含），须为合法日期
 * @param[in]  date_right      统计截止日期（含），须为合法日期且不早于 date_left
 * @return  ERR_OK 成功；ERR_NULL_PTR warehouse_code 为空；ERR_INVALID_ARG 日期非法或
 *          起止顺序颠倒、订单表字段解析失败；ERR_NO_MEM 表分配失败；其余为 csv_load 返回码
 * @note    入库/出库表按订单日期列过滤，闭区间 [date_left, date_right]；
 *          订单日期范围取命中订单的最早与最晚日期，无命中订单时输出"无"。
 */
int rp_print_order(const char *warehouse_code, Date date_left, Date date_right)
{
    if (warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    if (date_validate(&date_left) != ERR_OK || date_validate(&date_right) != ERR_OK) {
        return ERR_INVALID_ARG;
    }
    int left_value = date_left.year * 10000 + date_left.month * 100 + date_left.day;
    int right_value = date_right.year * 10000 + date_right.month * 100 + date_right.day;
    if (left_value > right_value) {
        return ERR_INVALID_ARG;
    }
    Table *p_inbound = (Table *)malloc(sizeof(Table));
    Table *p_outbound = (Table *)malloc(sizeof(Table));
    if (p_inbound == NULL || p_outbound == NULL) {
        free(p_inbound);
        free(p_outbound);
        return ERR_NO_MEM;
    }
    int rc = csv_load(p_inbound, WMS_IBFILE_PATH);
    if (rc == ERR_OK) {
        rc = csv_load(p_outbound, WMS_OBFILE_PATH);
    }
    int inbound_orders = 0;
    long long inbound_quantity = 0;
    long long inbound_amount = 0;
    int inbound_checked = 0;
    int inbound_unchecked = 0;
    int outbound_orders = 0;
    long long outbound_quantity = 0;
    long long outbound_amount = 0;
    int outbound_checked = 0;
    int outbound_unchecked = 0;
    int has_order = 0;
    int min_order_value = 0;
    int max_order_value = 0;
    for (int i = 0; rc == ERR_OK && i < p_inbound->data_row; i++) {
        if (str_cmp(p_inbound->td[i][IB_WAREHOUSE_CODE], warehouse_code) != 0) {
            continue;
        }
        Date order_date;
        if (date_parse(p_inbound->td[i][IB_DATE], &order_date) != ERR_OK) {
            rc = ERR_INVALID_ARG;
            break;
        }
        int order_value = order_date.year * 10000 + order_date.month * 100 + order_date.day;
        if (order_value < left_value || order_value > right_value) {
            continue;
        }
        int quantity = 0;
        int price = 0;
        if (num_parse_int(p_inbound->td[i][IB_QUANTITY], &quantity) != ERR_OK ||
            num_parse_int(p_inbound->td[i][IB_PRICE], &price) != ERR_OK) {
            rc = ERR_INVALID_ARG;
            break;
        }
        inbound_orders++;
        inbound_quantity += quantity;
        inbound_amount += (long long)quantity * price;
        if (str_cmp(p_inbound->td[i][IB_IS_CHECKED], "是") == 0) {
            inbound_checked++;
        } else {
            inbound_unchecked++;
        }
        if (!has_order) {
            min_order_value = order_value;
            max_order_value = order_value;
            has_order = 1;
        } else {
            if (order_value < min_order_value) {
                min_order_value = order_value;
            }
            if (order_value > max_order_value) {
                max_order_value = order_value;
            }
        }
    }
    for (int i = 0; rc == ERR_OK && i < p_outbound->data_row; i++) {
        if (str_cmp(p_outbound->td[i][OB_WAREHOUSE_CODE], warehouse_code) != 0) {
            continue;
        }
        Date order_date;
        if (date_parse(p_outbound->td[i][OB_DATE], &order_date) != ERR_OK) {
            rc = ERR_INVALID_ARG;
            break;
        }
        int order_value = order_date.year * 10000 + order_date.month * 100 + order_date.day;
        if (order_value < left_value || order_value > right_value) {
            continue;
        }
        int quantity = 0;
        int price = 0;
        if (num_parse_int(p_outbound->td[i][OB_QUANTITY], &quantity) != ERR_OK ||
            num_parse_int(p_outbound->td[i][OB_PRICE], &price) != ERR_OK) {
            rc = ERR_INVALID_ARG;
            break;
        }
        outbound_orders++;
        outbound_quantity += quantity;
        outbound_amount += (long long)quantity * price;
        if (str_cmp(p_outbound->td[i][OB_IS_CHECKED], "是") == 0) {
            outbound_checked++;
        } else {
            outbound_unchecked++;
        }
        if (!has_order) {
            min_order_value = order_value;
            max_order_value = order_value;
            has_order = 1;
        } else {
            if (order_value < min_order_value) {
                min_order_value = order_value;
            }
            if (order_value > max_order_value) {
                max_order_value = order_value;
            }
        }
    }
    char left_text[WMS_DATE_LEN];
    char right_text[WMS_DATE_LEN];
    if (rc == ERR_OK && has_order) {
        Date min_order_date;
        Date max_order_date;
        min_order_date.year = min_order_value / 10000;
        min_order_date.month = (min_order_value / 100) % 100;
        min_order_date.day = min_order_value % 100;
        max_order_date.year = max_order_value / 10000;
        max_order_date.month = (max_order_value / 100) % 100;
        max_order_date.day = max_order_value % 100;
        rc = date_format(&min_order_date, left_text, WMS_DATE_LEN);
        if (rc == ERR_OK) {
            rc = date_format(&max_order_date, right_text, WMS_DATE_LEN);
        }
    }
    if (rc == ERR_OK) {
        printf("入库订单数: %d 单\n", inbound_orders);
        printf("入库总数量: %I64d 件\n", inbound_quantity);
        printf("入库总金额: %I64d 元\n", inbound_amount);
        printf("已审批入库数: %d 单\n", inbound_checked);
        printf("未审批入库数: %d 单\n", inbound_unchecked);
        printf("出库订单数: %d 单\n", outbound_orders);
        printf("出库总数量: %I64d 件\n", outbound_quantity);
        printf("出库总金额: %I64d 元\n", outbound_amount);
        printf("已审批出库数: %d 单\n", outbound_checked);
        printf("未审批出库数: %d 单\n", outbound_unchecked);
        printf("订单总数: %d 单\n", inbound_orders + outbound_orders);
        printf("订单总金额: %I64d 元\n", inbound_amount + outbound_amount);
        if (has_order) {
            printf("订单日期范围: %s ~ %s\n", left_text, right_text);
        } else {
            printf("订单日期范围: 无\n");
        }
    }
    csv_free(&p_inbound);
    csv_free(&p_outbound);
    return rc;
}

/**
 * @brief  生成商品报表：先写 temp/goods_report.csv，再读回该文件用 table_print_all 打印。
 * @param[in]  warehouse_code  仓库编号，不可为 NULL；只统计该仓库
 * @param[in]  date_left       统计起始日期（含），须为合法日期
 * @param[in]  date_right      统计截止日期（含），须为合法日期且不早于 date_left
 * @return  ERR_OK 成功；ERR_NULL_PTR warehouse_code 为空；ERR_INVALID_ARG 日期非法或
 *          业务表字段解析失败；ERR_NO_MEM 表分配失败；ERR_LINES_EXCEED 行数超上限；
 *          其余为 csv_load / csv_save / table_print_all 返回码
 * @note    入库量、出库量按仓库 + 货物名称 + 规格匹配订单行，并按订单日期闭区间过滤；
 *          利润 = 出库量 × (售价 - 成本)；周转率 = 出库量 ÷ 当前库存（四舍五入保留两位
 *          小数，库存为 0 时记 0.00）；打印表格后再按实际命中的入库/出库订单输出
 *          "订单日期范围"，口径与 rp_print_order 一致；调用方保证 temp 目录存在。
 */
int rp_print_goods(const char *warehouse_code, Date date_left, Date date_right)
{
    if (warehouse_code == NULL) {
        return ERR_NULL_PTR;
    }
    if (date_validate(&date_left) != ERR_OK || date_validate(&date_right) != ERR_OK) {
        return ERR_INVALID_ARG;
    }
    int left_value = date_left.year * 10000 + date_left.month * 100 + date_left.day;
    int right_value = date_right.year * 10000 + date_right.month * 100 + date_right.day;
    if (left_value > right_value) {
        return ERR_INVALID_ARG;
    }
    Table *p_stock = (Table *)malloc(sizeof(Table));
    Table *p_inbound = (Table *)malloc(sizeof(Table));
    Table *p_outbound = (Table *)malloc(sizeof(Table));
    if (p_stock == NULL || p_inbound == NULL || p_outbound == NULL) {
        free(p_stock);
        free(p_inbound);
        free(p_outbound);
        return ERR_NO_MEM;
    }
    int rc = csv_load(p_stock, WMS_SIFILE_PATH);
    if (rc == ERR_OK) {
        rc = csv_load(p_inbound, WMS_IBFILE_PATH);
    }
    if (rc == ERR_OK) {
        rc = csv_load(p_outbound, WMS_OBFILE_PATH);
    }
    int has_order = 0;
    int min_order_value = 0;
    int max_order_value = 0;
    for (int j = 0; rc == ERR_OK && j < p_inbound->data_row; j++) {
        if (str_cmp(p_inbound->td[j][IB_WAREHOUSE_CODE], warehouse_code) != 0) {
            continue;
        }
        Date order_date;
        if (date_parse(p_inbound->td[j][IB_DATE], &order_date) != ERR_OK) {
            rc = ERR_INVALID_ARG;
            break;
        }
        int order_value = order_date.year * 10000 + order_date.month * 100 + order_date.day;
        if (order_value < left_value || order_value > right_value) {
            continue;
        }
        if (!has_order) {
            min_order_value = order_value;
            max_order_value = order_value;
            has_order = 1;
        } else {
            if (order_value < min_order_value) {
                min_order_value = order_value;
            }
            if (order_value > max_order_value) {
                max_order_value = order_value;
            }
        }
    }
    for (int j = 0; rc == ERR_OK && j < p_outbound->data_row; j++) {
        if (str_cmp(p_outbound->td[j][OB_WAREHOUSE_CODE], warehouse_code) != 0) {
            continue;
        }
        Date order_date;
        if (date_parse(p_outbound->td[j][OB_DATE], &order_date) != ERR_OK) {
            rc = ERR_INVALID_ARG;
            break;
        }
        int order_value = order_date.year * 10000 + order_date.month * 100 + order_date.day;
        if (order_value < left_value || order_value > right_value) {
            continue;
        }
        if (!has_order) {
            min_order_value = order_value;
            max_order_value = order_value;
            has_order = 1;
        } else {
            if (order_value < min_order_value) {
                min_order_value = order_value;
            }
            if (order_value > max_order_value) {
                max_order_value = order_value;
            }
        }
    }
    Table *p_report = NULL;
    if (rc == ERR_OK) {
        p_report = (Table *)malloc(sizeof(Table));
        if (p_report == NULL) {
            rc = ERR_NO_MEM;
        }
    }
    if (rc == ERR_OK) {
        rc = table_parse_head(p_report,
            "商品编号,名称,规格,库存成本,库存市值,潜在毛利,入库量,出库量,利润,周转率\n");
    }
    for (int i = 0; rc == ERR_OK && i < p_stock->data_row; i++) {
        if (str_cmp(p_stock->td[i][ST_WAREHOUSE_CODE], warehouse_code) != 0) {
            continue;
        }
        int quantity = 0;
        int purchase_price = 0;
        int selling_price = 0;
        if (num_parse_int(p_stock->td[i][ST_QUANTITY], &quantity) != ERR_OK ||
            num_parse_int(p_stock->td[i][ST_PURCHASE_PRICE], &purchase_price) != ERR_OK ||
            num_parse_int(p_stock->td[i][ST_SELLING_PRICE], &selling_price) != ERR_OK) {
            rc = ERR_INVALID_ARG;
            break;
        }
        long long inbound_quantity = 0;
        for (int j = 0; rc == ERR_OK && j < p_inbound->data_row; j++) {
            if (str_cmp(p_inbound->td[j][IB_WAREHOUSE_CODE], warehouse_code) != 0 ||
                str_cmp(p_inbound->td[j][IB_NAME], p_stock->td[i][ST_NAME]) != 0 ||
                str_cmp(p_inbound->td[j][IB_SPECIFICATION], p_stock->td[i][ST_SPECIFICATION]) != 0) {
                continue;
            }
            Date order_date;
            if (date_parse(p_inbound->td[j][IB_DATE], &order_date) != ERR_OK) {
                rc = ERR_INVALID_ARG;
                break;
            }
            int order_value = order_date.year * 10000 + order_date.month * 100 + order_date.day;
            if (order_value < left_value || order_value > right_value) {
                continue;
            }
            int order_quantity = 0;
            if (num_parse_int(p_inbound->td[j][IB_QUANTITY], &order_quantity) != ERR_OK) {
                rc = ERR_INVALID_ARG;
                break;
            }
            inbound_quantity += order_quantity;
        }
        long long outbound_quantity = 0;
        for (int j = 0; rc == ERR_OK && j < p_outbound->data_row; j++) {
            if (str_cmp(p_outbound->td[j][OB_WAREHOUSE_CODE], warehouse_code) != 0 ||
                str_cmp(p_outbound->td[j][OB_NAME], p_stock->td[i][ST_NAME]) != 0 ||
                str_cmp(p_outbound->td[j][OB_SPECIFICATION], p_stock->td[i][ST_SPECIFICATION]) != 0) {
                continue;
            }
            Date order_date;
            if (date_parse(p_outbound->td[j][OB_DATE], &order_date) != ERR_OK) {
                rc = ERR_INVALID_ARG;
                break;
            }
            int order_value = order_date.year * 10000 + order_date.month * 100 + order_date.day;
            if (order_value < left_value || order_value > right_value) {
                continue;
            }
            int order_quantity = 0;
            if (num_parse_int(p_outbound->td[j][OB_QUANTITY], &order_quantity) != ERR_OK) {
                rc = ERR_INVALID_ARG;
                break;
            }
            outbound_quantity += order_quantity;
        }
        if (rc != ERR_OK) {
            break;
        }
        if (p_report->data_row >= WMS_MAX_LINES) {
            rc = ERR_LINES_EXCEED;
            break;
        }
        long long stock_cost = (long long)quantity * purchase_price;
        long long stock_value = (long long)quantity * selling_price;
        long long potential_profit = stock_value - stock_cost;
        long long profit = outbound_quantity * ((long long)selling_price - purchase_price);
        long long turnover_hundred = 0;
        if (quantity > 0) {
            turnover_hundred = (outbound_quantity * 100 + quantity / 2) / quantity;
        }
        char turnover_text[WMS_TABLE_LEN];
        rc = str_format(turnover_text, WMS_TABLE_LEN, "%I64d.%02I64d",
            turnover_hundred / 100, turnover_hundred % 100);
        if (rc != ERR_OK) {
            break;
        }
        char line[WMS_INPUT_CAP];
        rc = str_format(line, WMS_INPUT_CAP, "%s,%s,%s,%I64d,%I64d,%I64d,%I64d,%I64d,%I64d,%s\n",
            p_stock->td[i][ST_CODE], p_stock->td[i][ST_NAME], p_stock->td[i][ST_SPECIFICATION],
            stock_cost, stock_value, potential_profit,
            inbound_quantity, outbound_quantity, profit, turnover_text);
        if (rc != ERR_OK) {
            break;
        }
        rc = table_parse_row(p_report, line);
    }
    const char *goods_report_path = "temp/goods_report.csv";
    if (rc == ERR_OK) {
        rc = csv_save(p_report, goods_report_path);
    }
    if (p_report != NULL) {
        csv_free(&p_report);
    }
    if (rc == ERR_OK) {
        Table *p_print = (Table *)malloc(sizeof(Table));
        if (p_print == NULL) {
            rc = ERR_NO_MEM;
        } else {
            rc = csv_load(p_print, goods_report_path);
            if (rc == ERR_OK) {
                rc = table_print_all(p_print, WMS_REPORT_TABLE_WIDTH);
            }
            csv_free(&p_print);
        }
    }
    char left_text[WMS_DATE_LEN];
    char right_text[WMS_DATE_LEN];
    if (rc == ERR_OK && has_order) {
        Date min_order_date;
        Date max_order_date;
        min_order_date.year = min_order_value / 10000;
        min_order_date.month = (min_order_value / 100) % 100;
        min_order_date.day = min_order_value % 100;
        max_order_date.year = max_order_value / 10000;
        max_order_date.month = (max_order_value / 100) % 100;
        max_order_date.day = max_order_value % 100;
        rc = date_format(&min_order_date, left_text, WMS_DATE_LEN);
        if (rc == ERR_OK) {
            rc = date_format(&max_order_date, right_text, WMS_DATE_LEN);
        }
    }
    if (rc == ERR_OK) {
        if (has_order) {
            printf("\n订单日期范围: %s ~ %s\n", left_text, right_text);
        } else {
            printf("\n订单日期范围: 无\n");
        }
    }
    csv_free(&p_stock);
    csv_free(&p_inbound);
    csv_free(&p_outbound);
    return rc;
}

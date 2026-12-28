/**
 * @file    report.h
 * @brief   报表统计（需求 F）：库存报表、订单报表、盘点报表、绩效报表。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 * @note    需求 F 有四种报表，单文件 600 行上限（表 10-7）压力大。超限时按子功能
 *          拆文件 report_stock.c / report_order.c，前缀仍 rp_；禁止 report1 /
 *          report2 这类编号尾巴，也禁止在文件名里堆动词（rp_print_stock.c 太长）。
 */

#ifndef WMS_REPORT_H
#define WMS_REPORT_H

#include <stddef.h>
#include "../common/types.h"

int rp_print_stock(const char *warehouse_code);
int rp_print_order(const char *warehouse_code, Date date_left, Date date_right);
int rp_print_goods(const char *warehouse_code, Date date_left, Date date_right);

#endif /* WMS_REPORT_H */

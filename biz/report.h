/**
 * @file    report.h
 * @brief   报表统计（需求 F）：库存报表、订单报表、盘点报表、绩效报表。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    需求 F 有四种报表，单文件 600 行上限（表 10-7）压力大。超限时按子功能
 *          拆文件 report_stock.c / report_order.c，前缀仍 rp_；禁止 report1 /
 *          report2 这类编号尾巴，也禁止在文件名里堆动词（rp_print_stock.c 太长）。
 */

#ifndef WMS_REPORT_H
#define WMS_REPORT_H

#include "../common/types.h"
#include "../common/error_code.h"
#include "../common/config.h"

/*
 * 命名约定
 *   模块前缀  rp_            对应需求 F
 *   类型      ReportFilter 报表查询条件（日期区间、仓库、商品、订单类型）
 *   枚举值    RP_ + 报表种类
 *   权限宏    PERM_RP_PRINT
 *   结构      前缀 + 动词 + 名词：rp_print_stock 读作「报表模块-打印-库存」
 *   取消      report_show / report_display / report1 / rep_print（应为 rp_）
 *
 * 待登记函数
 *   rp_print_stock   库存总量、变动、周转率报表
 *   rp_print_order   入库与出库订单统计：数量、金额、处理时效
 *   rp_print_scan    盘点结果报表：实际与系统数量差异
 *   rp_print_perf    绩效报表：按仓库指标评估效率
 *   rp_validate      校验 ReportFilter：起止日期先后、区间不超上限
 *
 * 待登记枚举值
 *   RP_STOCK         库存报表
 *   RP_ORDER         订单报表
 *   RP_SCAN          盘点报表
 *   RP_PERF          绩效报表
 */

#endif /* WMS_REPORT_H */

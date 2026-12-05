/**
 * @file    report.c
 * @brief   报表统计的实现。标识符命名要求见 report.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "report.h"

#include <stddef.h>

#include "../common/csv.h"
#include "../common/log.h"
#include "../common/num.h"
#include "../common/table.h"

/* TODO([姓名], 2026-12-04): 按 report.h 登记的清单实现函数体。
 *   输出全部经 table_print_*，单行不超 80 列（总则 4）；
 *   金额合计用 int 按分累加，周转率等比值用整数百分比避免浮点误差；
 *   本文件是 600 行上限（表 10-7）最先爆的一个，超了按子功能拆，不要堆在一个文件里。 */

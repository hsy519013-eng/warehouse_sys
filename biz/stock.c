/**
 * @file    stock.c
 * @brief   库存管理的实现。标识符命名要求见 stock.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "stock.h"

#include <stddef.h>

#include "../common/csv.h"
#include "../common/error_msg.h"
#include "../common/log.h"
#include "../common/table.h"

/* TODO([姓名], 2026-12-04): 按 stock.h 登记的清单实现函数体。
 *   st_adjust 每次改数量都必须同时写一条 StockLog，两者在同一事务里成对出现；
 *   盘点差异的计算不要用浮点，数量按件取整（规范（四）注释示例同理）；
 *   本文件若超 600 行（表 10-7），拆 stock_scan.c / stock_warn.c，前缀仍 st_。 */

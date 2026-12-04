/**
 * @file    outbound.c
 * @brief   出库管理的实现。标识符命名要求见 outbound.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本文件包含 stock.h：出库过账要扣减库存，属规范（五）6 允许的被调模块依赖。
 */

#include "outbound.h"

#include <stddef.h>

#include "stock.h"

#include "../common/csv.h"
#include "../common/error_msg.h"
#include "../common/log.h"

/* TODO([姓名], 2026-12-04): 按 outbound.h 登记的清单实现函数体。
 *   ob_commit 扣减前先查可用量，不足返回 ERR_STOCK_SHORT 且不写任何一行（先校验后落库）；
 *   「拣货」「发货」暂不单独立函数，按状态推进处理，避免引入 pick / ship 这类白名单外动词。 */

/**
 * @file    inbound.c
 * @brief   入库管理的实现。标识符命名要求见 inbound.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本文件包含 stock.h：入库过账要向库存写数，属规范（五）6 允许的
 *          「被调模块的头」依赖。这条边必须在本文件 @note 里写明，否则下次评审
 *          无法判断它是刻意依赖还是随手 include。
 */

#include "inbound.h"

#include <stddef.h>

#include "stock.h"

#include "../common/csv.h"
#include "../common/error_msg.h"
#include "../common/log.h"

/* TODO([姓名], 2026-12-04): 按 inbound.h 登记的清单实现函数体。
 *   ib_commit 逐行调 st_adjust，中途失败必须按已写入的副本回滚（表 10-6）；
 *   上架这一步在 shelve 未登记为白名单扩展前，一律用 ib_commit 表达，不另起 ib_shelve。 */

/**
 * @file    order.c
 * @brief   订单管理的实现。标识符命名要求见 order.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "order.h"

#include <stddef.h>

#include "../common/csv.h"
#include "../common/error_msg.h"
#include "../common/log.h"
#include "../common/num.h"

/* TODO([姓名], 2026-12-04): 按 order.h 登记的清单实现函数体。
 *   金额一律按「分」用 int 传递，禁止浮点累加（表 10-4 / 规范（四））；
 *   状态机推进前先调 od_can_transit 判断，非法跃迁返回 ERR_BAD_STATE；
 *   od_validate 只校验不改状态，落库动作全部集中在 od_commit。 */

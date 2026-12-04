/**
 * @file    notice.c
 * @brief   通知公告的实现。标识符命名要求见 notice.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "notice.h"

#include <stddef.h>

#include "../common/csv.h"
#include "../common/log.h"
#include "../common/table.h"

/* TODO([姓名], 2026-12-04): 按 notice.h 登记的清单实现函数体。
 *   定向推送按目标角色过滤，不新增 push / send 动词，落库动作统一为 notice_submit；
 *   中文正文按显示宽度算列宽，不要按字节数（中文一个字 3 字节，按字节会错位）。 */

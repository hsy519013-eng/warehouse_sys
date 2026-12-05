/**
 * @file    pager.c
 * @brief   列表分页的实现。标识符命名要求见 pager.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "pager.h"

#include <stddef.h>

/* TODO([姓名], 2026-12-04): 按 pager.h 登记的清单实现函数体。
 *   当前页号越界时夹到 [1, 总页数] 并返回 ERR_INVALID_ARG，不静默吞掉；
 *   打印一律走 table_print_*，不在本模块手写空格对齐（规范（七））。 */

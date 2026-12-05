/**
 * @file    csv.c
 * @brief   CSV 读写的实现。标识符命名要求见 csv.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "csv.h"

#include <stddef.h>
#include <stdio.h>

/* TODO([姓名], 2026-12-04): 按 csv.h 登记的清单实现函数体。
 *   每个 fopen 必须有配对的 fclose，提前 return 的分支用 goto cleanup 收尾
 *   （表 10-6「资源单一出口」）；csv_load 成功必须配对 csv_free。 */

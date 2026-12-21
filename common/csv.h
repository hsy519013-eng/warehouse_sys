/**
 * @file    csv.h
 * @brief   CSV 读写：把一张业务表整体载入内存、修改后整体落盘。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    每个 csv_load 成功必须对应一次 csv_free（规范（六）文件配对 / 内存配对行）。
 *          csv_free 中的 free 不在表 10-3 白名单内，但属规范（六）正文给定的固定名，
 *          照用；已登记在 README「规范内部不一致」一节。
 */

#ifndef WMS_CSV_H
#define WMS_CSV_H

#include <stddef.h>
#include "types.h"

int csv_load(Table *table, const char *filename);
int csv_save(Table *table, const char *filename);
int csv_save_remove(Table *table, const char *filename, int remove_row);
int csv_free(Table **table);

#endif /* WMS_CSV_H */

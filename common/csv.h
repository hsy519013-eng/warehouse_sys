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

/*
 * 命名约定（表 10-3 函数行）
 *   前缀 csv_ + 白名单动词 + 名词
 *   禁止：csv_read / csv_write（应为 load / save，见替换表）；csv_helper / csv_tmp
 *   业务层一律通过 repo_ 之外的 csv_ 接口读写，不直接 fopen 数据文件
 *
 * 待登记函数
 *   csv_load      整表读入内存，出参为表句柄
 *   csv_save      整表落盘
 *   csv_free      释放表句柄，返回后指针置 NULL
 *   csv_find      按主键查一行
 *   csv_add       追加一行
 *   csv_update    按主键改一行
 *   csv_remove    按主键删一行
 */

int csv_load(Table *table, const char *filename);
int csv_save(Table *table, const char *filename);
int csv_save_remove(Table *table, const char *filename, int remove_row);
int csv_free(Table **table);

#endif /* WMS_CSV_H */

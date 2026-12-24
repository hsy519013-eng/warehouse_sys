/**
 * @file    backup.h
 * @brief   数据备份与恢复（需求 G-3）：生成备份、列出备份、校验、恢复、删除。
 * @author  黄硕
 * @date    2026-12-07
 * @version 1.0.0
 * @note    本模块由原 biz/cfg.h 拆出。原文件把"运行期参数"和"数据备份"装在同一个
 *          cfg_ 前缀下，靠 cfg_load / cfg_save 的路径参数区分两件事——同一个名字
 *          两种行为，读名字看不出走的是哪条路。按需求 G-1 单列 biz/user.h 的同一
 *          处置，G-3 单列本模块。
 *          cfg_ 此后只负责运行期参数；备份与参数不得互相借用前缀。
 */

#ifndef WMS_BACKUP_H
#define WMS_BACKUP_H

#include <stddef.h>

int bak_create(void);
int bak_list(void);
int bak_remove(const char *backup_file);
int bak_load(const char *backup_file);

#endif /* WMS_BACKUP_H */

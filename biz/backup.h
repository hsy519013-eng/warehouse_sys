/**
 * @file    backup.h
 * @brief   数据备份与恢复（需求 G-3）：生成备份、列出备份、恢复、删除。
 * @author  黄硕
 * @date    2026-12-07
 * @version 1.0.0
 * @note    本模块由原 biz/cfg.h 拆出，原运行期参数模块 biz/cfg.h/.c 已删除，项目只保留
 *          备份这组 bak_ 函数。本模块没有 bak_validate：恢复直接覆盖 csv 目录，恢复前
 *          不做校验，也不自动备份当前数据。
 */

#ifndef WMS_BACKUP_H
#define WMS_BACKUP_H

#include <stddef.h>

int bak_create(void);
int bak_list(void);
int bak_remove(const char *backup_file);
int bak_load(const char *backup_file);

#endif /* WMS_BACKUP_H */

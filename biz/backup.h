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

/*
 * 包含说明：本文件当前无原型，故不包含任何头文件（谁用谁包含）。
 * 原型落地时按实际用到的类型补：size_t 补 <stddef.h>，BackupInfo 补 types.h。
 */

/*
 * 命名约定（表 10-3 函数行 / 结构体类型行 / 宏行）
 *   模块前缀  bak_           对应需求 G-3。文件名用全词 backup.c、前缀用缩写，
 *                            与 user.c 配 usr_、report.c 配 rp_ 同一习惯
 *   类型      BackupInfo     备份集信息：编号、创建时间戳、表数量、总字节数
 *   枚举值    BAK_ + 备份类型  BAK_FULL（全量）、BAK_INCREMENT（增量）
 *   权限宏    PERM_BAK_CREATE / PERM_BAK_LOAD / PERM_BAK_REMOVE
 *             （PERM_ 是域前缀，接模块大写加白名单动词，动词不得越界）
 *   配置宏    WMS_BAK_DIR    备份目录，编译期常量，登记在 common/config.h
 *   参数键    CFG_BAK_MAX_COUNT  保留份数，运行期可改，登记在 biz/cfg.h
 *   取消      bak_restore / bak_recover / bak_rollback（三个动词均不在白名单）；
 *             bak_backup（动词位写成了名词）；bak_do / bak_manage / bak_check
 *
 * 待登记函数（动词全部在白名单内：create / list / validate / load / remove）
 *   bak_create    生成一份备份：把当前全部数据表复制到 WMS_BAK_DIR 下带时间戳的
 *                 子目录，备份编号由出参返回
 *   bak_list      列出已有备份（编号、创建时间、表数量、总字节数），无备份返回
 *                 ERR_NOT_FOUND
 *   bak_validate  校验一份备份的完整性：文件是否齐、表头列数是否与当前一致。
 *                 只校验、不改状态
 *   bak_load      从指定备份恢复数据，会覆盖现有数据，失败按副本回滚。
 *                 "恢复"只能落在 load 上，因为 restore 不在白名单（见本块取消项）
 *   bak_remove    删除一份指定备份；正在使用的那份不得删，返回 ERR_BAD_STATE
 *
 * 返回码复用现有码，不新增：读失败 ERR_IO、备份不存在 ERR_NOT_FOUND、
 * 同一秒重复生成 ERR_DUP_KEY、在用不可删 ERR_BAD_STATE。
 */

int bak_create(void);
int bak_list(void);
int bak_remove(const char *backup_file);
int bak_load(const char *backup_file);

#endif /* WMS_BACKUP_H */

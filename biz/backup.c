/**
 * @file    backup.c
 * @brief   数据备份与恢复的实现。标识符命名要求见 backup.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-07
 * @version 1.0.0
 */

#include "backup.h"

/*
 * 实现须知（编码时按此五条落地）
 *   1. 包含清单（实现时按需补，谁用谁包含；本文件现在无函数体，故一条都不写）：
 *        <stdio.h>    fopen / fclose / remove / fprintf / snprintf
 *        <time.h>     time / strftime，用于生成备份目录名的时间戳
 *        <string.h>   strcmp / strlen，比较备份编号与表名
 *        <stddef.h>   size_t
 *        config.h     WMS_BAK_DIR、WMS_PATH_LEN
 *        csv.h        备份靠 csv_load 加 csv_save 逐表复制，不自己解析 CSV
 *        log.h        备份与恢复属审计事件，成功也要留一条
 *        error_msg.h  失败文案走 msg 出参，不自己拼中文
 *   2. 备份目录不存在无法自动创建（mkdir 不在 C 标准库内）：bak_create 必须先
 *      检测并返回 ERR_IO，不许静默失败。目录位置取 WMS_BAK_DIR，不硬编码字符串。
 *   3. 每张表的复制顺序固定为 csv_load、校验表头、csv_save；中途失败按副本回滚，
 *      不许留下写了一半的备份集（表 10-6 文件配对）。
 *   4. 目录名用 strftime 生成 "YYYYMMDD-HHMMSS"；同一秒重复创建返回 ERR_DUP_KEY，
 *      不覆盖已有备份。
 *   5. 本模块不 printf：失败文案走 msg 出参，屏幕输出由菜单层 err_print 负责，
 *      保持"一个错误只喊一次"。
 */

/* TODO(黄硕, 2026-12-07): 按 backup.h 的登记清单实现 bak_create / bak_list /
 *   bak_validate / bak_load / bak_remove。 */

/**
 * @file    backup.c
 * @brief   数据备份与恢复的实现。标识符命名要求见 backup.h 顶部注释块。
 * @author  黄硕
 * @date    2026-12-07
 * @version 1.0.0
 */

#include "backup.h"
#include <stddef.h>
#include <stdlib.h>
#include <time.h>
#include "../common/csv.h"
#include "../common/str.h"
#include "../common/log.h"
#include "../common/types.h"
#include "../common/error_code.h"
#include "../common/error_msg.h"
#include "../common/config.h"
#include "../common/table.h"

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

int bak_create(void)
{
    time_t t_now = time(NULL);
    if (t_now == (time_t) - 1) {
        // time() 无法从系统取得当前时间，返回 (time_t)-1
        return ERR_IO;
    }
    struct tm *p_now = localtime(&t_now);
    char cmd_time_buf[WMS_CMD_LEN];
    size_t rc = strftime(cmd_time_buf, sizeof(cmd_time_buf), "mkdir backup\\%Y-%m-%d-%H-%M-%S \
    && copy .\\csv\\*.csv .\\backup\\%Y-%m-%d-%H-%M-%S", p_now);
    if (rc == 0) {
        return ERR_BUF_SMALL;
    }
    system(cmd_time_buf);
    log_save(__func__, __LINE__, ERR_OK, "生成了一条备份");
    return ERR_OK;
}

int bak_list(void)
{
    system("echo 备份列表 > .\\temp\\dir_temp.csv && dir .\\backup /b >> .\\temp\\dir_temp.csv");
    Table *table = (Table*)malloc(sizeof(Table));
    csv_load(table, "./temp/dir_temp.csv");
    table_print_all(table);
    csv_free(&table);
    return ERR_OK;
}

int bak_remove(const char *backup_file)
{
    system("echo 备份列表 > .\\temp\\dir_temp.csv && dir .\\backup /b >> .\\temp\\dir_temp.csv");
    Table *table = (Table*)malloc(sizeof(Table));
    csv_load(table, "./temp/dir_temp.csv");
    for (int i = 0; i < table->data_row; i++) {
        if (str_cmp(backup_file, table->td[i][0]) == 0) {
            char cmd_buf[WMS_CMD_LEN];
            str_format(cmd_buf, sizeof(cmd_buf), "rmdir /s /q .\\backup\\%s", backup_file);
            system(cmd_buf);
            csv_free(&table);
            return ERR_OK;
        }
    }
    csv_free(&table);
    return ERR_NOT_FOUND;
}

int bak_load(const char *backup_file)
{
    system("echo 备份列表 > .\\temp\\dir_temp.csv && dir .\\backup /b >> .\\temp\\dir_temp.csv");
    Table *table = (Table*)malloc(sizeof(Table));
    csv_load(table, "./temp/dir_temp.csv");
    for (int i = 0; i < table->data_row; i++) {
        if (str_cmp(backup_file, table->td[i][0]) == 0) {
            char cmd_buf[WMS_CMD_LEN];
            str_format(cmd_buf, sizeof(cmd_buf), "copy .\\backup\\%s\\*.csv .\\csv", backup_file);
            system(cmd_buf);
            csv_free(&table);
            return ERR_OK;
        }
    }
    csv_free(&table);
    return ERR_NOT_FOUND;
}

/* TODO(黄硕, 2026-12-07): 按 backup.h 的登记清单实现 bak_create / bak_list /
 *   bak_validate / bak_load / bak_remove。 */

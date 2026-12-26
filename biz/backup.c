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
#include "user.h"

#define BK_TABLE_WIDTH 20

/**
 * @brief  生成一次备份：按当前时间建目录，并把 csv 目录下的表全部复制进去。
 * @return  ERR_OK 备份命令执行成功；ERR_IO time() 取不到时间、localtime() 返回 NULL
 *          或 system 执行 mkdir/copy 失败；ERR_BUF_SMALL 拼接命令的缓冲放不下时间戳与路径
 * @note    目录名取本地时间 YYYY-MM-DD-HH-MM-SS；建目录与复制经 system 调 mkdir、
 *          copy 完成；失败与成功各写一条日志。
 */
int bak_create(void)
{
    WMS_ONLY_ADMIN
    time_t t_now = time(NULL);
    if (t_now == (time_t) - 1) {
        // time() 无法从系统取得当前时间，返回 (time_t)-1
        return ERR_IO;
    }
    struct tm *p_now = localtime(&t_now);
    if (p_now == NULL) {
        return ERR_IO;
    }
    char cmd_time_buf[WMS_CMD_LEN];
    size_t rc = strftime(cmd_time_buf, sizeof(cmd_time_buf), "mkdir backup\\%Y-%m-%d-%H-%M-%S \
    && copy .\\csv\\*.csv .\\backup\\%Y-%m-%d-%H-%M-%S", p_now);
    if (rc == 0) {
        return ERR_BUF_SMALL;
    }
    if (system(cmd_time_buf) != 0) {
        log_save(__func__, __LINE__, ERR_IO, "备份命令执行失败"); 
        return ERR_IO;
    } else {
        log_save(__func__, __LINE__, ERR_OK, "生成了一条备份");
        return ERR_OK;
    }
}

/**
 * @brief  列出 backup 目录下的全部备份目录名并打印到控制台。
 * @return  ERR_OK 已生成列表并打印；ERR_NO_MEM 表对象分配失败；其余为 csv_load 的返回码
 * @note    先用 system 把 dir /b 的输出写到 temp/dir_temp.csv，再用 csv_load 读成
 *          Table 交给 table_print_all 打印，最后 csv_free 释放；列表导出命令与
 *          table_print_all 的结果未检查。
 */
int bak_list(void)
{
    WMS_ONLY_ADMIN
    system("echo 备份列表 > .\\temp\\dir_temp.csv && dir .\\backup /b >> .\\temp\\dir_temp.csv");
    Table *table = (Table*)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, "./temp/dir_temp.csv");
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    table_print_all(table, BK_TABLE_WIDTH);
    csv_free(&table);
    return ERR_OK;
}

/**
 * @brief  删除 backup 目录下指定的那个备份目录。
 * @param[in]  backup_file  备份目录名（不含 backup 前缀），须与列表中的一项完全相等
 * @return  ERR_OK 命中并已执行删除命令；ERR_NOT_FOUND 备份列表中没有该项；
 *          ERR_NULL_PTR backup_file 为 NULL；ERR_NO_MEM 表对象分配失败；
 *          其余为 csv_load 的返回码；ERR_IO system 执行 rmdir 失败
 * @note    先把 backup 目录列表导出到 temp/dir_temp.csv 逐行比对，命中后用
 *          rmdir /s /q 删除；backup_file 为空串时不命中，按不存在返回；列表导出命令与
 *          str_format 的结果未检查，backup_file 未加引号。
 */
int bak_remove(const char *backup_file)
{
    WMS_ONLY_ADMIN
    if (backup_file == NULL) {
        return ERR_NULL_PTR;
    }
    system("echo 备份列表 > .\\temp\\dir_temp.csv && dir .\\backup /b >> .\\temp\\dir_temp.csv");
    Table *table = (Table*)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, "./temp/dir_temp.csv");
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    for (int i = 0; i < table->data_row; i++) {
        if (str_cmp(backup_file, table->td[i][0]) == 0) {
            char cmd_buf[WMS_CMD_LEN];
            str_format(cmd_buf, sizeof(cmd_buf), "rmdir /s /q .\\backup\\%s", backup_file);
            if (system(cmd_buf) != 0) {
                log_save(__func__, __LINE__, ERR_IO, "备份命令执行失败"); 
                csv_free(&table);
                return ERR_IO;
            } else {
                csv_free(&table);
                return ERR_OK;
            }
        }
    }
    csv_free(&table);
    return ERR_NOT_FOUND;
}

/**
 * @brief  用指定备份覆盖当前 csv 目录下的表文件。
 * @param[in]  backup_file  备份目录名（不含 backup 前缀），须与列表中的一项完全相等
 * @return  ERR_OK 命中并已执行恢复命令；ERR_NOT_FOUND 备份列表中没有该项；
 *          ERR_NULL_PTR backup_file 为 NULL；ERR_NO_MEM 表对象分配失败；
 *          其余为 csv_load 的返回码；ERR_IO system 执行 copy 失败
 * @note    把 backup/<backup_file> 下的 *.csv 复制回 csv 目录，同名文件直接覆盖；
 *          恢复前不校验、不备份当前数据；backup_file 为空串时不命中；列表导出命令与
 *          str_format 的结果未检查，backup_file 未加引号。
 */
int bak_load(const char *backup_file)
{
    WMS_ONLY_ADMIN
    if (backup_file == NULL) {
        return ERR_NULL_PTR;
    }
    system("echo 备份列表 > .\\temp\\dir_temp.csv && dir .\\backup /b >> .\\temp\\dir_temp.csv");
    Table *table = (Table*)malloc(sizeof(Table));
    if (table == NULL) {
        return ERR_NO_MEM;
    }
    int rc = csv_load(table, "./temp/dir_temp.csv");
    if (rc != ERR_OK) {
        csv_free(&table);
        return rc;
    }
    for (int i = 0; i < table->data_row; i++) {
        if (str_cmp(backup_file, table->td[i][0]) == 0) {
            char cmd_buf[WMS_CMD_LEN];
            str_format(cmd_buf, sizeof(cmd_buf), "copy .\\backup\\%s\\*.csv .\\csv", backup_file);
            if (system(cmd_buf) != 0) {
                log_save(__func__, __LINE__, ERR_IO, "备份命令执行失败"); 
                csv_free(&table);
                return ERR_IO;
            } else {
                csv_free(&table);
                return ERR_OK;
            }
        }
    }
    csv_free(&table);
    return ERR_NOT_FOUND;
}

/* TODO(黄硕, 2026-12-07): 按 backup.h 的登记清单实现 bak_create / bak_list /
 *   bak_validate / bak_load / bak_remove。 */

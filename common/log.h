/**
 * @file    log.h
 * @brief   运行日志：面向排查的细节（函数名、行号、错误码）落盘。
 * @author  黄硕
 * @date    2026-12-06
 * @version 1.0.0
 * @note    规范表 10-6「文案分层」：面向用户的话进 msg（中文短句），面向排查的细节
 *          进本模块。两个通道不得混用——把错误码写进 msg 给用户看，或把中文客套话
 *          写进日志，都算分层失效。
 */

#ifndef WMS_LOG_H
#define WMS_LOG_H

#include <stddef.h>


/*
 * 命名约定（表 10-3 函数行 + 全局行）
 *   前缀 log_ + 白名单动词 + 名词
 *   文件级句柄  static FILE *g_log_fp;  仅 log.c 内可见（表 10-3 全局行正例）
 *   禁止：log_write（write 不在白名单，替换表指向 save）；裸全局 FILE *fp
 *   禁止：在别的 .c 里直接 fopen 日志文件
 *
 * 待登记函数
 *   log_init      打开日志文件，失败时降级到 stderr 而不是退出进程（规范（六）禁 exit）
 *   log_save      写一条记录：时间 + __func__ + 行号 + 错误码 + 附注
 *   log_close     关闭句柄，指针置 NULL。close 不在白名单，但「关闭」改写成 save 会
 *                 被读成写盘，属 README 第四节第 5 条 b 项允许的登记型扩展，与 csv_free 同性质
 */

int log_init(const char *log_path);
int log_save(const char *p_func, int line, int err_code, const char *p_note);
int log_close(void);

#endif /* WMS_LOG_H */

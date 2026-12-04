/**
 * @file    log.c
 * @brief   运行日志的实现。标识符命名要求见 log.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "log.h"

#include <stddef.h>
#include <stdio.h>

/* 文件级句柄：static + g_ 前缀，仅本文件可见（表 10-3 全局行）。
 * TODO([姓名], 2026-12-04): 在此定义 static FILE *g_log_fp; 并在 log_init 中赋值，
 *   log_close 中关闭后置 NULL。定义与初始化随实现一并完成，本骨架不写。 */

/* TODO([姓名], 2026-12-04): 按 log.h 登记的清单实现函数体。
 *   每条记录含 __func__ 与行号（表 10-6「错误不得静默」的排查侧）；
 *   打开日志失败时降级到 stderr，不得调用 exit / abort（表 10-6「禁止进程退出」）。 */

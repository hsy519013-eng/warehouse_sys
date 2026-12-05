/**
 * @file    cfg.c
 * @brief   系统设置的实现。标识符命名要求见 cfg.h 顶部注释块。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "cfg.h"

#include <stddef.h>

#include "../common/csv.h"
#include "../common/error_msg.h"
#include "../common/log.h"

/* TODO([姓名], 2026-12-04): 按 cfg.h 登记的清单实现函数体。
 *   备份与恢复不另起函数名，靠 cfg_load / cfg_save 的路径参数区分；
 *   参数值改动后必须落盘，不允许"内存里改了、进程退出就丢"；
 *   本模块只管运行期参数，编译期常量在 common/config.h，两者不得互相 include 对方的宏。 */

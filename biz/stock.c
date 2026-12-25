/**
 * @file    stock.c
 * @brief   库存管理的实现。标识符命名要求见 stock.h 顶部注释块。
 * @author  赵敏
 * @date    2026-12-04
 * @version 1.0.0
 */

#include "stock.h"

#include <stddef.h>
// 头文件用什么加什么，如果需要改动其他文件跟我通知一声
#include "../common/csv.h"
#include "../common/error_msg.h"
#include "../common/log.h"
#include "../common/table.h"

int stock_low_limit;
int stock_high_limit;

// 下面写函数定义
// 尽量用已有的函数
// 写法和warehouse.c类似,可做参考
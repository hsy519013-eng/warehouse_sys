/**
 * @file    date.h
 * @brief   日期解析与格式化：文本 "YYYY-MM-DD" 与 Date 结构互转。公共层，不依赖任何业务模块。
 * @author  赵敏
 * @date    2026-12-21
 * @version 1.0.0
 * @note    归公共层，被入库、出库、订单等多个 biz 模块共用。命名取 date_ 而非 time_：
 *          项目类型是 Date（年/月/日，见 types.h），语义不是 libc 的 time_t；
 *          且 time.h 与 C 标准库 <time.h> 同名，Windows 下会优先命中并遮蔽标准头。
 */

#ifndef WMS_DATE_H
#define WMS_DATE_H

#include <stddef.h>
#include "types.h"
// 添加头文件在.c中加，这里只放和声明有关的头文件

/*
 *
 * 待登记函数
 *   date_validate  只校验 Date 的年月日是否为真实存在的日期（含闰年 2 月）
 *   date_parse     把 "YYYY-MM-DD" 文本解析为 Date 并校验日历合法性；
 *                  格式错、非数字或日期不存在返回 ERR_INVALID_ARG
 *   date_format    把 Date 格式化为 "YYYY-MM-DD"；容量不足返回 ERR_BUF_SMALL
 *
 */

#endif /* WMS_DATE_H */

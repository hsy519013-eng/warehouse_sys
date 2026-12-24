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
#define WMS_DATE_LEN 11

#include <stddef.h>
#include "types.h"

int date_validate(const Date *p_date);
int date_parse(const char *p_text, Date *p_date);
int date_format(const Date *p_date, char *p_dest, int cap);

#endif /* WMS_DATE_H */

/**
 * @file    pager.h
 * @brief   列表分页：页数计算、按页取数、页头页脚的打印。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本模块由原 biz/page_manage.c 拆出。原文件名中的 manage 不在动词白名单内，
 *          且需求 A-H 八类功能里没有「页面管理」这一项，故按实际职责归入公共层。
 *          若其真实职责是主菜单 / 界面导航而非列表翻页，则应改名为 menu.c 并移回
 *          biz/，前缀改 menu_——此事尚未定论，编码前先确认。
 */

#ifndef WMS_PAGER_H
#define WMS_PAGER_H

#include <stddef.h>

/*
 * 命名约定（表 10-3 函数行）
 *   前缀 pager_ + 白名单动词 + 名词
 *   禁止：pager_next / pager_prev / pager_goto —— next / prev / goto 均不在白名单内
 *   翻页动作的真实语义是「加载第 n 页数据」与「打印页头页脚」，据此取名：
 *
 * 待登记函数
 *   pager_load     加载第 n 页数据（n 越界时夹到边界，返回 ERR_INVALID_ARG）
 *   pager_print    打印页头与页脚（第 x / y 页）
 *   pager_format   计算总页数与当前页偏移（无输出，纯计算）
 */

#endif /* WMS_PAGER_H */

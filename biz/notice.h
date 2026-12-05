/**
 * @file    notice.h
 * @brief   通知公告（需求 H）：公告发布、分类发布、按角色定向推送。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 * @note    「推送」不新增 push 动词（不在白名单）：定向推送的实质是「按目标角色发布
 *          一条公告」，落库动作用 notice_submit 表达，目标角色靠 Notice 的字段区分。
 */

#ifndef WMS_NOTICE_H
#define WMS_NOTICE_H

#include "../common/types.h"
#include "../common/error_code.h"
#include "../common/config.h"

/*
 * 命名约定
 *   模块前缀  notice_        对应需求 H（取全名不缩写：nt_ 与循环变量 n 太近）
 *   类型      Notice 公告（标题、正文、分类、目标角色、发布时间）
 *   枚举值    NOTICE_ + 范围名
 *   权限宏    PERM_NOTICE_SUBMIT
 *   取消      notice_push / notice_do / nt_add / notice_send（send 不在白名单）
 *
 * 待登记函数
 *   notice_create   拟写公告（标题、正文、分类、目标范围）
 *   notice_submit   发布：按目标角色落库并置发布时间
 *   notice_find     按公告编号查一条
 *   notice_list     按分类、目标角色、时间列出公告
 *   notice_print    在控制台打印公告正文（走 table_print_* 做边框）
 *   notice_validate 校验：标题非空、正文不超 WMS_MSG_CAP、目标角色合法
 *
 * 待登记枚举值（分类与定向范围）
 *   NOTICE_SYSTEM    系统通知
 *   NOTICE_STOCK     库存类公告
 *   NOTICE_ORDER     订单类公告
 *   NOTICE_ALL       全体可见
 *   NOTICE_ROLE      仅指定角色可见（配合 USR_* 角色值）
 */

#endif /* WMS_NOTICE_H */

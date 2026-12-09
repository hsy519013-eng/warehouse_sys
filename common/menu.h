/**
 * @file    menu.h
 * @brief   控制台菜单：选项列表的打印、用户选择的解析。
 * @author  黄硕
 * @date    2026-12-06
 * @version 1.0.0
 * @note    本模块只提供机制，不含任何业务概念：它打印"一组文本加序号"，并把一行
 *          输入解析成序号。菜单里有哪些功能项、排列顺序，归调用方——main.c 的主
 *          菜单表、各 biz 模块的二级菜单表——本模块不出现任何功能名称。
 *          机制留公共层、内容留调用方，才能让 main 与 9 个业务模块共用同一套
 *          显示与选择逻辑，不必各写一遍。
 */

#ifndef WMS_MENU_H
#define WMS_MENU_H

#include <stddef.h>

/*
 * 包含说明：本文件当前无原型，故不包含任何头文件（谁用谁包含）。
 * 原型落地时按实际用到的类型补：size_t 补 <stddef.h>，MenuItem 补 types.h，
 * 顺序按规范（五）第 2 条：自身头文件、C 标准库、项目公共层。
 */

/*
 * 命名约定（表 10-3 函数行）
 *   前缀 menu_ + 白名单动词 + 名词
 *   白名单里只有两个动词能对上本模块的两件事：
 *     print  把选项列表打到控制台
 *     parse  把一行输入解析成选项号
 *   禁止：menu_show / menu_display（应为 print）；menu_select / menu_choose /
 *         menu_get（select / choose / get 均不在白名单）；menu_next / menu_prev
 *
 * 待登记函数
 *   menu_print    打印标题与选项列表，0 号固定为"返回"，由本函数自动补，
 *                 调用方的菜单表里不必再写这一项
 *   menu_parse    把一行输入解析成选项号并校验范围，非数字或越界返回
 *                 ERR_INVALID_ARG，0 表示返回（纯计算，不读 stdin、不打印）
 *
 * 待登记类型（本文件不定义）
 *   MenuItem      菜单项：显示文本 + 所需权限位。按 types.h 的准入标准
 *                 （两个及以上模块共用）登记到 common/types.h，本文件只引用；
 *                 公共层每加一个界面类型就往 .h 里塞一个，才会退化成大杂烩
 */

int menu_print_main(const char *warehouse_id);
int menu_print_warehouse(const char *warehouse_id);
int menu_print_stock(const char *warehouse_id);
int menu_print_order(const char *warehouse_id);
int menu_print_inbound(const char *warehouse_id);
int menu_print_outbound(const char *warehouse_id);
int menu_print_report(const char *warehouse_id);
int menu_print_user(const char *warehouse_id);
int menu_print_backup(const char *warehouse_id);
int menu_print_notice(const char *warehouse_id);

#endif /* WMS_MENU_H */

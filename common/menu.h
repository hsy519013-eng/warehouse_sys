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

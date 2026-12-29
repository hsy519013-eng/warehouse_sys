/**
 * @file    menu.h
 * @brief   控制台菜单：选项列表的打印、用户选择的解析。
 * @author  黄硕
 * @date    2026-12-06
 * @version 1.0.0
 * @note    本模块集中维护各页面的菜单文本与选项，只负责打印列表，不读取输入、不做业务判断；
 *          menu_print_stock / menu_print_report 要求 warehouse_id 非 NULL，否则不打印并返回
 *          ERR_BAD_STATE；其余菜单在 warehouse_id 为 NULL 时按各自文案显示"无"/"全部"或忽略该参数。
 *          菜单项编号与 main.c 中各页面的序号分支保持一致。
 */

#ifndef WMS_MENU_H
#define WMS_MENU_H

#include <stddef.h>

int menu_print_main(const char *warehouse_id);
int menu_print_warehouse(const char *warehouse_id);
int menu_print_stock(const char *warehouse_id);
int menu_print_inbound(const char *warehouse_id);
int menu_print_outbound(const char *warehouse_id);
int menu_print_report(const char *warehouse_id);
int menu_print_user(const char *warehouse_id);
int menu_print_backup(const char *warehouse_id);

#endif /* WMS_MENU_H */

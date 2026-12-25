/**
 * @file    stock.h
 * @brief   库存管理：商品主档维护、上下架设置、库存预警、库存盘点与调整。
 * @author  赵敏
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本模块只负责库存这一摊：按当前仓库读写 stockitem.csv，维护商品的编号、名称、
 *          规格、数量、进价、售价、库位与上架状态 is_shelved。menu_print_stock 的 8 项
 *          （查询全部商品、录入新商品、删除商品、修改商品信息、修改预警信息、核对库存
 *          信息、上架商品、下架商品）都落在这张表上。
 *          与入库、出库的分工：单据、日期、审查员与审核流程归 ib_、ob_、od_ 模块；
 *          入库、出库过账后调 st_adjust 改数量，库存只认数量结果，不追单据来源。
 *          上架、下架不另立两个函数，同用 st_update_shelved(row, is_shelved)：
 *          1 上架、0 下架，菜单 7、8 各传其一。
 *          需求 B 含商品管理、库存盘点、库存预警、库存调整四个子功能；单文件接近表 10-7
 *          的 600 行上限时按子功能拆 stock_scan.c / stock_warn.c，前缀仍为 st_，
 *          不得出现 stock2.c 这类编号尾巴（反面模式 #3）。
 */

#ifndef WMS_STOCK_H
#define WMS_STOCK_H

#include <stddef.h>
#include "../common/types.h"

extern int stock_low_limit;
extern int stock_high_limit;

// 任务：编写并测试这些函数

/*
 * 待登记函数
 *   st_add             录入商品（编号、名称、规格、数量、进价、售价、库位）
 *   st_update          修改对应行的商品信息(不包括上架状态)
 *   st_update_shelved  改变一个对应行商品的上架状态
 *   st_remove          删除对应行的商品
 *   st_find            按对应行列出库存详细信息
 *   st_list            列出当前仓库的所有库存信息
 *   st_search          按关键字列出库存信息
 *   st_search_code     按商品编号查找对应行
 *   st_scan            实际数量与系统数量核对,产出差异,用户传入一个校验的csv,第一列为编号第二列为数量
 *   st_warn            扫描上下限预警
 *   st_adjust          用户传入一个校验的csv,第一列为编号第二列为数量,以此数据改变系统数量
 *   st_validate        入参校验：数量非负、价格非负、库位格式 */

#endif /* WMS_STOCK_H */

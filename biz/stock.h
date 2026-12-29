/**
 * @file    stock.h
 * @brief   库存管理：商品主档维护、上下架设置、库存预警、库存盘点与调整。
 * @author  赵敏
 * @date    2026-12-04
 * @version 1.0.0
 * @note    本模块只负责库存这一摊：按当前仓库读写 stockitem.csv，维护商品的编号、名称、
 *          规格、数量、上下限、进价、售价、库位与上架状态 is_shelved。menu_print_stock 的 10 项
 *          （查询全部商品、关键字查找商品、查询超上下限的商品、录入新商品、修改商品信息、
 *          删除商品、核对库存信息、从其他文件更新商品库存数量、上架商品、下架商品）
 *          都落在这张表上。
 *          与入库、出库的分工：单据、日期与审核流程归 ib_、ob_ 模块，审核通过时由
 *          ib_check / ob_check 调用 st_adjust_quantity 按货物名称与规格增减库存；
 *          库存数量只由本模块维护，"从其他文件更新商品库存数量" 先由 st_scan 生成差异文件
 *          （路径由调用方传入，命令行用 temp/differ.csv），再由 st_adjust 按差异文件改写数量。
 *          上架、下架不另立两个函数，同用 st_update_shelved(row, is_shelved)：
 *          1 上架、0 下架，菜单 9、10 各传其一。
 *          需求 B 含商品管理、库存盘点、库存预警、库存调整四个子功能；单文件接近表 10-7
 *          的 600 行上限时按子功能拆 stock_scan.c / stock_warn.c，前缀仍为 st_，
 *          不得出现 stock2.c 这类编号尾巴（反面模式 #3）。
 */

#ifndef WMS_STOCK_H
#define WMS_STOCK_H

#include <stddef.h>
#include "../common/types.h"

enum StockItemCol {
    ST_CODE,
    ST_NAME,
    ST_SPECIFICATION,
    ST_QUANTITY,
    ST_LOW_LIMIT,
    ST_HIGH_LIMIT,
    ST_PURCHASE_PRICE,
    ST_SELLING_PRICE,
    ST_WAREHOUSE_CODE,
    ST_LOCATION,
    ST_IS_SHELVED
};

int st_format(char *dest, StockItem *stock);
int st_add(StockItem *stock, const char *warehouse_code);
int st_remove(int row, const char *warehouse_code);
int st_update(int row, StockItem *stock, const char *warehouse_code);
int st_update_shelved(int row, StockItem *stock, const char *warehouse_code);
int st_list(const char *warehouse_code);
int st_search(const char *keywords, const char *warehouse_code);
int st_find(int row, const char *warehouse_code);
int st_search_code(const char *code, const char *warehouse_code);
int st_warn(const char *warehouse_code);
int st_scan(const char *src_scan_csvfile, const char *dest_differ_csvfile, const char *warehouse_code);
int st_adjust(const char *dest_differ_csvfile, const char *warehouse_code);
int st_adjust_quantity(const char *name, const char *specification, int delta, const char *warehouse_code);

#endif /* WMS_STOCK_H */

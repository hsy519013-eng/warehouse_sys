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
 *          与入库、出库的分工：单据、日期、审查员与审核流程归 ib_、ob_ 模块；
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

/*
 * 待定义函数功能
 *   st_format          将一条库存记录按 stockitem.csv 列顺序格式化为一行文本
 *   st_add             录入一条商品记录并保存到 stockitem.csv
 *   st_remove          按数据行下标删除一条商品记录
 *   st_update          按数据行下标修改商品信息（不含上架状态 is_shelved）
 *   st_update_shelved  按数据行下标修改商品的上架状态（取 stock->is_shelved）
 *   st_list            列出当前仓库的全部库存信息
 *   st_search          按关键字在各列做子串匹配并打印库存记录
 *   st_find            按数据行下标查看一条商品库存详细信息
 *   st_search_code     按商品编号精确查找对应商品行
 *   st_warn            扫描库存数量是否超出预警下限或上限，列出预警商品信息
 *   st_scan            传入校验 CSV（第一列编号、第二列实际数量），与系统数量核对后在
 *                      temp 下生成 differ.csv（编号,系统数量,实际数量）并打印
 *   st_adjust          按 differ.csv 中的实际数量更新对应商品的系统数量
 *   warehouse_code     所有带该参数的函数都要求非 NULL（NULL 返回 ERR_NULL_PTR），
 *                      只对属于该仓库的商品生效；修改/删除时行不属于该仓库返回 ERR_NOT_FOUND
 */

#endif /* WMS_STOCK_H */

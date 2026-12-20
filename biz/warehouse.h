/**
 * @file    warehouse.h
 * @brief   仓库信息管理（需求 A）：仓库主档的录入、修改、删除、跨仓查询。
 * @author  [姓名]
 * @date    2026-12-04
 * @version 1.0.0
 */

#ifndef WMS_WAREHOUSE_H
#define WMS_WAREHOUSE_H

#include "../common/types.h"
#include "../common/error_code.h"
#include "../common/config.h"

/*
 * 命名约定
 *   模块前缀  wh_            对应需求 A
 *   类型      Warehouse      PascalCase，禁止 warehouse_t / WH / STOCK 这类残留
 *   枚举值    WH_ + 状态名    全大写下划线
 *   权限宏    PERM_WH_UPDATE
 *   取消      addWarehouse / warehouse_add / wh_check / wh2_xxx / wh_new
 *
 * 待登记函数
 *   wh_add        录入仓库基本信息（编号、名称、位置、面积、负责人）
 *   wh_update     修改仓库信息
 *   wh_remove     删除仓库（存在在库商品时返回 ERR_BAD_STATE）
 *   wh_find       按仓库编号查一个，查不到返回 ERR_NOT_FOUND
 *   wh_list       列出全部仓库，供跨仓调拨选择
 *   wh_validate   入参校验：编号格式、面积正数、负责人非空（只校验，不改状态）
 *
 * 待登记枚举值
 *   WH_ACTIVE     启用
 *   WH_DISABLED   停用（停用仓不参与调拨）
 */

enum WarehouseCol {
    WH_CODE,
    WH_NAME,
    WH_LOCATION,
    WH_AREA,
    WH_MANAGER
};

int wh_format(char *dest, Warehouse *warehouse);
int wh_add(Warehouse *warehouse);
int wh_remove(int row);
int wh_update(int row, Warehouse *warehouse);
int wh_list(void);
int wh_search(const char *keywords);
int wh_find(int row);
int wh_search_code(const char *code);

#endif /* WMS_WAREHOUSE_H */

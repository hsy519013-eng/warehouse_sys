/**
 * @file    warehouse.h
 * @brief   仓库信息管理（需求 A）：仓库主档的录入、修改、删除、跨仓查询。
 * @author  黄硕
 * @date    2026-12-04
 * @version 1.0.0
 */

#ifndef WMS_WAREHOUSE_H
#define WMS_WAREHOUSE_H

#include "../common/types.h"
#include "../common/error_code.h"
#include "../common/config.h"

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
